/*
  Filename   : CodeGenVisitor.hh
  Author     : Dr. Zoppetti, Sohil Ramani
  Course     : CMSC 435
  Date       : 12/2/2026
  Assignment : 10, Code Generation
  Description: Visitor that walks the AST and emits LLVM IR
*/

#pragma once

/************************************************************/
// System includes

#include <iostream>
#include <memory>
#include <string_view>
#include <vector>

#include <llvm/IR/IRBuilder.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/Module.h>
#include <llvm/IR/Value.h>

/************************************************************/
// Local includes

#include "Ast.hh"

/************************************************************/

class CodeGenVisitor
{
public:
  explicit CodeGenVisitor (std::string_view moduleName = "CMinusModule");

  // Primary code generation entry point.
  void
  codeGen (const AstNodePtr& root);

  // Outputs the generated LLVM IR.
  void
  printIR (std::ostream& out = std::cout) const;

private:
  // Generate code for a node. Null node returns nullptr.
  llvm::Value*
  visit (const AstNodePtr& node);

  // Node-specific codegen helpers.
  llvm::Value*
  codeGenNode (const ProgramNode& n);

  llvm::Value*
  codeGenNode (const VarDeclNode& n);

  llvm::Value*
  codeGenNode (const FunDeclNode& n);

  llvm::Value*
  codeGenNode (const ParamDeclNode& n);

  llvm::Value*
  codeGenNode (const CompoundStmtNode& n);

  llvm::Value*
  codeGenNode (const ExprStmtNode& n);

  llvm::Value*
  codeGenNode (const IfStmtNode& n);

  llvm::Value*
  codeGenNode (const WhileStmtNode& n);

  llvm::Value*
  codeGenNode (const ReturnStmtNode& n);

  llvm::Value*
  codeGenNode (const AssignExprNode& n);

  llvm::Value*
  codeGenNode (const BinaryExprNode& n);

  llvm::Value*
  codeGenNode (const VarExprNode& n);

  llvm::Value*
  codeGenNode (const CallExprNode& n);

  llvm::Value*
  codeGenNode (const NumExprNode& n);

  llvm::Value*
  codeGenLValue (const VarExprNode& node);

  llvm::Type*
  getType (TypeSpecifier type) const;

  llvm::FunctionType*
  getFunctionType (const FunDeclNode& decl) const;

  llvm::Function*
  getFunction (FunDeclNode* decl);

  llvm::AllocaInst*
  createEntryAlloca (llvm::Type* type, const std::string& name);

  llvm::Value*
  toBool (llvm::Value* value);

  void
  branchIfOpen (llvm::BasicBlock* target);

private:
  // LLVM context infrastructure.
  std::unique_ptr<llvm::LLVMContext> context_;
  std::unique_ptr<llvm::Module> module_;
  std::unique_ptr<llvm::IRBuilder<>> builder_;

  // Code generation state tracking.
  llvm::Function* currentFunction_ { nullptr };
};