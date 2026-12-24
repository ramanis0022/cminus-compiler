/*
  Filename   : SymbolTableVisitor.cc
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 11/9/2026
  Assignment : 8, Symbol Table
  Description: Pairs each use with its declaration
*/

/************************************************************/
// System includes

#include <utility>
#include <variant>

/************************************************************/
// Local includes

#include "SymbolTableVisitor.hh"

/************************************************************/

SemanticError::SemanticError (std::size_t line,
                              std::size_t column,
                              std::string message)
    : std::runtime_error ("Semantic error"),
      line_ (line),
      column_ (column),
      message_ (std::move (message))
{
}

std::size_t
SemanticError::line () const noexcept
{
  return line_;
}

std::size_t
SemanticError::column () const noexcept
{
  return column_;
}

const std::string&
SemanticError::message () const noexcept
{
  return message_;
}

/************************************************************/

/*
  Opens the global scope adds-
    int input (void)
    void output  (int)
*/
SymbolTableVisitor::SymbolTableVisitor ()
{
  enterScope ();

  inputDecl_.returnType = TypeSpecifier::Int;
  inputDecl_.identifier = "input";

  outputDecl_.returnType = TypeSpecifier::Void;
  outputDecl_.identifier = "output";
  ParamDeclNode param;
  param.type = TypeSpecifier::Int;
  param.identifier = "value";
  outputDecl_.params.push_back (makeAstNode<ParamDeclNode> (std::move (param)));

  insertSymbol ("input", &inputDecl_);
  insertSymbol ("output", &outputDecl_);
}

/************************************************************/

void
SymbolTableVisitor::visit (const AstNodePtr& nodePtr)
{
  if (nodePtr)
    visit (*nodePtr);
}

/************************************************************/

// Figures out what type of nodem decl added to table and use is looked up
void
SymbolTableVisitor::visit (AstNode& node)
{
  if (auto* program = std::get_if<ProgramNode> (&node.data))
  {
    for (const AstNodePtr& decl : program->declarations)
      visit (decl);
  }
  else if (auto* var = std::get_if<VarDeclNode> (&node.data))
  {
    if (!insertSymbol (var->identifier, var))
    {
      throw SemanticError (var->line,
                           var->column,
                           "Redeclaration of variable '" + var->identifier +
                             "'");
    }
  }
  else if (auto* param = std::get_if<ParamDeclNode> (&node.data))
  {
    if (!insertSymbol (param->identifier, param))
    {
      throw SemanticError (param->line,
                           param->column,
                           "Redeclaration of variable '" + param->identifier +
                             "'");
    }
  }
  else if (auto* function = std::get_if<FunDeclNode> (&node.data))
  {
    if (!insertSymbol (function->identifier, function))
    {
      throw SemanticError (function->line,
                           function->column,
                           "Redeclaration of variable '" +
                             function->identifier + "'");
    }
    enterScope ();

    for (const AstNodePtr& param : function->params)
      visit (param);

    auto& body = std::get<CompoundStmtNode> (function->body->data);

    for (const AstNodePtr& decl : body.localDecls)
      visit (decl);

    for (const AstNodePtr& stmt : body.stmtList)
      visit (stmt);

    exitScope ();
  }
  else if (auto* compound = std::get_if<CompoundStmtNode> (&node.data))
  {
    enterScope ();

    for (const AstNodePtr& decl : compound->localDecls)
      visit (decl);

    for (const AstNodePtr& stmt : compound->stmtList)
      visit (stmt);

    exitScope ();
  }
  else if (auto* exprStmt = std::get_if<ExprStmtNode> (&node.data))
  {
    visit (exprStmt->expr);
  }
  else if (auto* ifStmt = std::get_if<IfStmtNode> (&node.data))
  {
    visit (ifStmt->condition);
    visit (ifStmt->thenStmt);
    visit (ifStmt->elseStmt);
  }
  else if (auto* whileStmt = std::get_if<WhileStmtNode> (&node.data))
  {
    visit (whileStmt->condition);
    visit (whileStmt->body);
  }
  else if (auto* returnStmt = std::get_if<ReturnStmtNode> (&node.data))
  {
    visit (returnStmt->expr);
  }
  else if (auto* assign = std::get_if<AssignExprNode> (&node.data))
  {
    visit (assign->var);
    visit (assign->expression);
  }
  else if (auto* binary = std::get_if<BinaryExprNode> (&node.data))
  {
    visit (binary->left);
    visit (binary->right);
  }
  else if (auto* varExpr = std::get_if<VarExprNode> (&node.data))
  {
    std::optional<Symbol> symbol = lookupSymbol (varExpr->identifier);

    if (symbol && std::holds_alternative<VarDeclNode*> (*symbol))
    {
      varExpr->declNode = std::get<VarDeclNode*> (*symbol);
    }
    else if (symbol && std::holds_alternative<ParamDeclNode*> (*symbol))
    {
      varExpr->declNode = std::get<ParamDeclNode*> (*symbol);
    }
    else
    {
      throw SemanticError (varExpr->line,
                           varExpr->column,
                           "Undeclared variable '" + varExpr->identifier + "'");
    }

    visit (varExpr->index);
  }
  else if (auto* call = std::get_if<CallExprNode> (&node.data))
  {
    std::optional<Symbol> symbol = lookupSymbol (call->identifier);

    if (!symbol || !std::holds_alternative<FunDeclNode*> (*symbol))
    {
      throw SemanticError (call->line,
                           call->column,
                           "Undeclared variable '" + call->identifier + "'");
    }

    call->declNode = std::get<FunDeclNode*> (*symbol);

    for (const AstNodePtr& arg : call->args)
      visit (arg);
  }
}

/************************************************************/

void
SymbolTableVisitor::enterScope ()
{
  scopeStack_.emplace_back ();
}

/************************************************************/

void
SymbolTableVisitor::exitScope ()
{
  scopeStack_.pop_back ();
}

/************************************************************/

// Add to the innermost scope
bool
SymbolTableVisitor::insertSymbol (const std::string& name, Symbol sym)
{
  return scopeStack_.back ().emplace (name, sym).second;
}

/************************************************************/

// Search from the innermost scope out
std::optional<Symbol>
SymbolTableVisitor::lookupSymbol (const std::string& name) const
{
  for (auto scope = scopeStack_.rbegin (); scope != scopeStack_.rend ();
       ++scope)
  {
    auto found = scope->find (name);

    if (found != scope->end ())
      return found->second;
  }

  return std::nullopt;
}