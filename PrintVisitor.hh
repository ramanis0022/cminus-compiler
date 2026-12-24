/*
  Filename   : PrintVisitor.hh
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 10/26/2026
  Assignment : 6, AST
  Description: Visitor that pretty prints the AST
*/

#pragma once

/************************************************************/
// System includes

#include <cstddef>
#include <ostream>
#include <string_view>
#include <vector>

/************************************************************/
// Local includes

#include "Ast.hh"

/************************************************************/
// Prints AST with std::visit
class PrintVisitor
{
public:
  explicit PrintVisitor (std::ostream& out);

  // Visit child node. Null children print nothing.
  void
  print (const AstNodePtr& node);

  void
  operator() (const ProgramNode& node);

  void
  operator() (const VarDeclNode& node);

  void
  operator() (const FunDeclNode& node);

  void
  operator() (const ParamDeclNode& node);

  void
  operator() (const CompoundStmtNode& node);

  void
  operator() (const ExprStmtNode& node);

  void
  operator() (const IfStmtNode& node);

  void
  operator() (const WhileStmtNode& node);

  void
  operator() (const ReturnStmtNode& node);

  void
  operator() (const AssignExprNode& node);

  void
  operator() (const BinaryExprNode& node);

  void
  operator() (const VarExprNode& node);

  void
  operator() (const CallExprNode& node);

  void
  operator() (const NumExprNode& node);

private:
  // Write the current indent
  std::ostream&
  printIndent ();

  // Print each child one level deeper
  void
  printChild (const AstNodePtr& node);

  void
  printChildren (const std::vector<AstNodePtr>& nodes);

  // Print label line one level deeper and the child under it.
  void
  printSection (std::string_view label, const AstNodePtr& node);

  void
  printSection (std::string_view label, const std::vector<AstNodePtr>& nodes);

private:
  std::ostream& out_;
  std::size_t depth_ { 0 };
};
