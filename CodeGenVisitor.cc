/*
  Filename   : CodeGenVisitor.cc
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 12/2/2026
  Assignment : 10, Code Generation
  Description: Emits LLVM IR for the C- AST
*/

/************************************************************/
// System includes

#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

#include <llvm/IR/Verifier.h>
#include <llvm/Support/raw_os_ostream.h>
#include <llvm/Support/raw_ostream.h>

/************************************************************/
// Local includes

#include "CodeGenVisitor.hh"

/************************************************************/
// Private declarations

namespace
{
// True if the variable is an array, decl or param
bool
isArrayVar (const VarDeclSymbol& decl);
}

/************************************************************/

CodeGenVisitor::CodeGenVisitor (std::string_view moduleName)
    : context_ (std::make_unique<llvm::LLVMContext> ()),
      module_ (
        std::make_unique<llvm::Module> (std::string (moduleName), *context_)),
      builder_ (std::make_unique<llvm::IRBuilder<>> (*context_))
{
}

/************************************************************/

// Generates the module then checks that the IR is valid.
void
CodeGenVisitor::codeGen (const AstNodePtr& root)
{
  visit (root);

  if (llvm::verifyModule (*module_, &llvm::errs ()))
    throw std::runtime_error ("Generated invalid LLVM IR");
}

/************************************************************/

// Writes the module's IR
void
CodeGenVisitor::printIR (std::ostream& out) const
{
  llvm::raw_os_ostream llvmOut (out);
  module_->print (llvmOut, nullptr);
}

/************************************************************/

llvm::Value*
CodeGenVisitor::visit (const AstNodePtr& node)
{
  if (!node)
    return nullptr;

  return std::visit ([this] (const auto& n) { return codeGenNode (n); },
                     node->data);
}

/************************************************************/

// Generates each global declaration and function
llvm::Value*
CodeGenVisitor::codeGenNode (const ProgramNode& n)
{
  for (const AstNodePtr& decl : n.declarations)
    visit (decl);

  return nullptr;
}

/************************************************************/

// Global -> GlobalVariable   Local -> alloca.
llvm::Value*
CodeGenVisitor::codeGenNode (const VarDeclNode& n)
{
  llvm::Type* type = builder_->getInt32Ty ();

  if (n.arraySize)
    type = llvm::ArrayType::get (type, *n.arraySize);

  if (currentFunction_)
  {
    n.llvmValue = createEntryAlloca (type, n.identifier);
  }
  else
  {
    n.llvmValue = new llvm::GlobalVariable (*module_,
                                            type,
                                            false,
                                            llvm::GlobalValue::ExternalLinkage,
                                            llvm::Constant::getNullValue (type),
                                            n.identifier);
  }

  return nullptr;
}

/************************************************************/

// Creates function then parameter to an alloca, emits body.
llvm::Value*
CodeGenVisitor::codeGenNode (const FunDeclNode& n)
{
  llvm::Function* function =
    llvm::Function::Create (getFunctionType (n),
                            llvm::Function::ExternalLinkage,
                            n.identifier,
                            module_.get ());

  n.llvmValue = function;
  currentFunction_ = function;

  builder_->SetInsertPoint (
    llvm::BasicBlock::Create (*context_, "entry", function));

  std::size_t index = 0;

  for (llvm::Argument& arg : function->args ())
  {
    const auto& param = std::get<ParamDeclNode> (n.params[index]->data);

    arg.setName (param.identifier);
    llvm::AllocaInst* slot =
      createEntryAlloca (arg.getType (), param.identifier);
    builder_->CreateStore (&arg, slot);
    param.llvmValue = slot;
    ++index;
  }

  visit (n.body);

  if (!builder_->GetInsertBlock ()->getTerminator ())
  {
    if (function->getReturnType ()->isVoidTy ())
      builder_->CreateRetVoid ();
    else
      builder_->CreateRet (builder_->getInt32 (0));
  }

  currentFunction_ = nullptr;

  return function;
}

/************************************************************/

// Parameters handled by function node
llvm::Value*
CodeGenVisitor::codeGenNode (const ParamDeclNode&)
{
  return nullptr;
}

/************************************************************/

// Local decls then statements
llvm::Value*
CodeGenVisitor::codeGenNode (const CompoundStmtNode& n)
{
  for (const AstNodePtr& decl : n.localDecls)
    visit (decl);

  for (const AstNodePtr& stmt : n.stmtList)
    visit (stmt);

  return nullptr;
}

/************************************************************/

// Empty statement null expression
llvm::Value*
CodeGenVisitor::codeGenNode (const ExprStmtNode& n)
{
  visit (n.expr);

  return nullptr;
}

/************************************************************/

// condition -> then / else -> merge
llvm::Value*
CodeGenVisitor::codeGenNode (const IfStmtNode& n)
{
  llvm::Value* condition = toBool (visit (n.condition));

  llvm::BasicBlock* thenBlock =
    llvm::BasicBlock::Create (*context_, "then", currentFunction_);
  llvm::BasicBlock* elseBlock =
    n.elseStmt ? llvm::BasicBlock::Create (*context_, "else", currentFunction_)
               : nullptr;
  llvm::BasicBlock* mergeBlock =
    llvm::BasicBlock::Create (*context_, "endif", currentFunction_);

  builder_->CreateCondBr (
    condition, thenBlock, elseBlock ? elseBlock : mergeBlock);

  builder_->SetInsertPoint (thenBlock);
  visit (n.thenStmt);
  branchIfOpen (mergeBlock);

  if (elseBlock)
  {
    builder_->SetInsertPoint (elseBlock);
    visit (n.elseStmt);
    branchIfOpen (mergeBlock);
  }

  builder_->SetInsertPoint (mergeBlock);

  return nullptr;
}

/************************************************************/

// cond block tests - body jump back to cond
llvm::Value*
CodeGenVisitor::codeGenNode (const WhileStmtNode& n)
{
  llvm::BasicBlock* condBlock =
    llvm::BasicBlock::Create (*context_, "while.cond", currentFunction_);
  llvm::BasicBlock* bodyBlock =
    llvm::BasicBlock::Create (*context_, "while.body", currentFunction_);
  llvm::BasicBlock* endBlock =
    llvm::BasicBlock::Create (*context_, "while.end", currentFunction_);

  builder_->CreateBr (condBlock);

  builder_->SetInsertPoint (condBlock);
  builder_->CreateCondBr (toBool (visit (n.condition)), bodyBlock, endBlock);

  builder_->SetInsertPoint (bodyBlock);
  visit (n.body);
  branchIfOpen (condBlock);

  builder_->SetInsertPoint (endBlock);

  return nullptr;
}

/************************************************************/

/*
  Emits the return, then starts a new block so  statements
  after don't land after a terminator
*/
llvm::Value*
CodeGenVisitor::codeGenNode (const ReturnStmtNode& n)
{
  llvm::Value* value = visit (n.expr);

  if (currentFunction_->getReturnType ()->isVoidTy ())
    builder_->CreateRetVoid ();
  else
    builder_->CreateRet (value ? value : builder_->getInt32 (0));

  builder_->SetInsertPoint (
    llvm::BasicBlock::Create (*context_, "after.return", currentFunction_));

  return nullptr;
}

/************************************************************/

// Store the right side at  left sides address -value is the right side.
llvm::Value*
CodeGenVisitor::codeGenNode (const AssignExprNode& n)
{
  llvm::Value* address = codeGenLValue (std::get<VarExprNode> (n.var->data));
  llvm::Value* value = visit (n.expression);

  builder_->CreateStore (value, address);

  return value;
}

/************************************************************/

// Arithmetic gives a i32, comparison gives a i1 widened to i32.
llvm::Value*
CodeGenVisitor::codeGenNode (const BinaryExprNode& n)
{
  llvm::Value* left = visit (n.left);
  llvm::Value* right = visit (n.right);
  llvm::Value* result = nullptr;

  switch (n.op)
  {
    case TokenType::Plus:
      return builder_->CreateAdd (left, right, "addtmp");

    case TokenType::Minus:
      return builder_->CreateSub (left, right, "subtmp");

    case TokenType::Multiply:
      return builder_->CreateMul (left, right, "multmp");

    case TokenType::Divide:
      return builder_->CreateSDiv (left, right, "divtmp");

    case TokenType::Less:
      result = builder_->CreateICmpSLT (left, right);
      break;

    case TokenType::LessEqual:
      result = builder_->CreateICmpSLE (left, right);
      break;

    case TokenType::Greater:
      result = builder_->CreateICmpSGT (left, right);
      break;

    case TokenType::GreaterEqual:
      result = builder_->CreateICmpSGE (left, right);
      break;

    case TokenType::Equal:
      result = builder_->CreateICmpEQ (left, right);
      break;

    default:
      result = builder_->CreateICmpNE (left, right);
      break;
  }

  return builder_->CreateZExt (result, builder_->getInt32Ty (), "booltmp");
}

/************************************************************/

/*
  Reading var loads it, array name with no index not loaded
  address is passed
*/
llvm::Value*
CodeGenVisitor::codeGenNode (const VarExprNode& n)
{
  llvm::Value* address = codeGenLValue (n);

  if (!n.index && isArrayVar (n.declNode))
    return address;

  return builder_->CreateLoad (builder_->getInt32Ty (), address, n.identifier);
}

/************************************************************/

// Evals args and calls the function
llvm::Value*
CodeGenVisitor::codeGenNode (const CallExprNode& n)
{
  llvm::Function* callee = getFunction (n.declNode);
  std::vector<llvm::Value*> args;

  for (const AstNodePtr& arg : n.args)
    args.push_back (visit (arg));

  // No name for void call
  if (callee->getReturnType ()->isVoidTy ())
    return builder_->CreateCall (callee, args);

  return builder_->CreateCall (callee, args, "calltmp");
}

/************************************************************/

llvm::Value*
CodeGenVisitor::codeGenNode (const NumExprNode& n)
{
  return builder_->getInt32 (n.value);
}

/************************************************************/

/*
  Address of variable
  Array params hold a pointer,load first
  Go to element with index
*/
llvm::Value*
CodeGenVisitor::codeGenLValue (const VarExprNode& node)
{
  llvm::Value* base =
    std::visit ([] (auto* decl) { return decl->llvmValue; }, node.declNode);

  auto* param = std::get_if<ParamDeclNode*> (&node.declNode);

  if (param && (*param)->isArray)
  {
    base = builder_->CreateLoad (
      llvm::PointerType::getUnqual (*context_), base, node.identifier + ".ptr");
  }

  if (!node.index)
    return base;

  llvm::Value* index = visit (node.index);

  return builder_->CreateGEP (
    builder_->getInt32Ty (), base, index, node.identifier + ".elem");
}

/************************************************************/

llvm::Type*
CodeGenVisitor::getType (TypeSpecifier type) const
{
  return type == TypeSpecifier::Int ? builder_->getInt32Ty ()
                                    : builder_->getVoidTy ();
}

/************************************************************/

// int params are i32, array params are pointers
llvm::FunctionType*
CodeGenVisitor::getFunctionType (const FunDeclNode& decl) const
{
  std::vector<llvm::Type*> paramTypes;

  for (const AstNodePtr& p : decl.params)
  {
    const auto& param = std::get<ParamDeclNode> (p->data);

    llvm::Type* type = builder_->getInt32Ty ();

    if (param.isArray)
      type = llvm::PointerType::getUnqual (*context_);

    paramTypes.push_back (type);
  }

  return llvm::FunctionType::get (getType (decl.returnType), paramTypes, false);
}

/************************************************************/

/*
  Returns the llvm::Function for a decl
*/
llvm::Function*
CodeGenVisitor::getFunction (FunDeclNode* decl)
{
  if (!decl->llvmValue)
  {
    decl->llvmValue = llvm::Function::Create (getFunctionType (*decl),
                                              llvm::Function::ExternalLinkage,
                                              decl->identifier,
                                              module_.get ());
  }

  return llvm::cast<llvm::Function> (decl->llvmValue);
}

/************************************************************/

// Allocas go at top of entry block
llvm::AllocaInst*
CodeGenVisitor::createEntryAlloca (llvm::Type* type, const std::string& name)
{
  llvm::BasicBlock& entry = currentFunction_->getEntryBlock ();
  llvm::IRBuilder<> entryBuilder (&entry, entry.begin ());

  return entryBuilder.CreateAlloca (type, nullptr, name);
}

/************************************************************/

// i32 -> i1
llvm::Value*
CodeGenVisitor::toBool (llvm::Value* value)
{
  return builder_->CreateICmpNE (value, builder_->getInt32 (0), "tobool");
}

/************************************************************/

// Jump to target unless block already ended
void
CodeGenVisitor::branchIfOpen (llvm::BasicBlock* target)
{
  if (!builder_->GetInsertBlock ()->getTerminator ())
    builder_->CreateBr (target);
}

/************************************************************/

namespace
{
bool
isArrayVar (const VarDeclSymbol& decl)
{
  if (auto* var = std::get_if<VarDeclNode*> (&decl))
    return (*var)->arraySize.has_value ();

  return std::get<ParamDeclNode*> (decl)->isArray;
}
}