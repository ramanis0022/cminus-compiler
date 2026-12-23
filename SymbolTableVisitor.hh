/*
  Filename   : SymbolTableVisitor.hh
  Author     : Dr. Zoppetti, Sohil Ramani
  Course     : CMSC 435
  Date       : 11/9/2026
  Assignment : 8, Symbol Table
  Description: Example
*/

#pragma once

#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "Ast.hh"

// Symbols stored in the table (Variables, Parameters, Functions).
using Symbol = std::variant<VarDeclNode*, ParamDeclNode*, FunDeclNode*>;

// A symbol error (undeclared or redeclared) with its source location.
class SemanticError : public std::runtime_error
{
public:
  SemanticError (std::size_t line, std::size_t column, std::string message);

  std::size_t
  line () const noexcept;

  std::size_t
  column () const noexcept;

  const std::string&
  message () const noexcept;

private:
  std::size_t line_;
  std::size_t column_;
  std::string message_;
};

class SymbolTableVisitor
{
public:
  SymbolTableVisitor ();

  void
  visit (const AstNodePtr& nodePtr);

private:
  void
  visit (AstNode& node);

  void
  enterScope ();

  void
  exitScope ();

  bool
  insertSymbol (const std::string& name, Symbol sym);

  std::optional<Symbol>
  lookupSymbol (const std::string& name) const;

private:
  std::vector<std::unordered_map<std::string, Symbol>> scopeStack_;

  // Built-in I/O function decls for input() and output().
  FunDeclNode inputDecl_;
  FunDeclNode outputDecl_;
};