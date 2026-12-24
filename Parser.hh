/*
  Filename   : Parser.hh
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 11/9/2026
  Assignment : 8, Symbol Table
  Description: RD Parser Declaration for C- (builds an AST)
*/

#pragma once

/************************************************************/
// System includes

#include <initializer_list>
#include <stdexcept>
#include <string>
#include <vector>

/************************************************************/
// Local includes

#include "Ast.hh"
#include "Scanner.hh"
#include "Token.hh"

/************************************************************/

// Syntax error records the location and token information
class ParseError : public std::runtime_error
{
public:
  ParseError (std::size_t line,
              std::size_t column,
              std::vector<TokenType> expected,
              std::string actual);

  std::size_t
  line () const noexcept;

  std::size_t
  column () const noexcept;

  const std::vector<TokenType>&
  expected () const noexcept;

  const std::string&
  actual () const noexcept;

private:
  std::size_t line_;
  std::size_t column_;
  std::vector<TokenType> expected_;
  std::string actual_;
};

class ScanError : public std::runtime_error
{
public:
  explicit ScanError (const Token& token);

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

class Parser
{
public:
  explicit Parser (Scanner scanner);

  // Parses the whole program and returns root
  AstNodePtr
  parse ();

private:
  // Save the current token and replace it with the next one.
  Token
  advance ();

  // Check that the current token matches expected, then advance or parseerror
  Token
  match (TokenType expected);

  // Check whether the current token has the requested type.
  bool
  check (TokenType type) const;

  [[noreturn]]
  void
  fail (std::initializer_list<TokenType> expected) const;

  [[noreturn]]
  void
  fail (std::vector<TokenType> expected) const;

  // program -> declaration { declaration }
  AstNodePtr
  parseProgram ();

  // declaration -> type-specifier Id ( '(' params ')' compound-stmt
  //                                  | [ '[' Num ']' ] ';' )
  AstNodePtr
  parseDecl ();

  // [ '[' Num ']' ] ';'
  AstNodePtr
  parseVarDeclTail (TypeSpecifier type, const Token& id);

  // type-specifier -> 'int' | 'void'
  TypeSpecifier
  parseTypeSpec ();

  // params -> 'void' | param { ',' param }
  std::vector<AstNodePtr>
  parseParams ();

  // param -> type-specifier Id [ '[' ']' ]
  AstNodePtr
  parseParam ();

  // compound-stmt -> '{' { var-declaration } { statement } '}'
  AstNodePtr
  parseCompoundStmt ();

  // var-declaration -> type-specifier Id [ '[' Num ']' ] ';'
  AstNodePtr
  parseVarDecl ();

  // statement -> expression-stmt | compound-stmt | selection-stmt
  //            | iteration-stmt | return-stmt
  AstNodePtr
  parseStatement ();

  // expression-stmt -> [ expression ] ';'
  AstNodePtr
  parseExpressionStmt ();

  // selection-stmt -> 'if' '(' expression ')' statement [ 'else' statement ]
  AstNodePtr
  parseSelectionStmt ();

  // iteration-stmt -> 'while' '(' expression ')' statement
  AstNodePtr
  parseIterationStmt ();

  // return-stmt -> 'return' [ expression ] ';'
  AstNodePtr
  parseReturnStmt ();

  // expression -> Id expression-id-tail | simple-expression
  // expression-id-tail -> '[' expression ']' [ '=' expression | simple-tail ]
  //                     | '(' args ')' simple-tail
  //                     | '=' expression
  //                     | simple-tail
  AstNodePtr
  parseExpression ();

  // simple-expression -> additive-expression [ relop additive-expression ]
  AstNodePtr
  parseSimpleExpression ();

  // simple-tail -> { mulop factor } { addop term } [ relop additive-expression
  // ] 'left' is the already-parsed leftmost operand (a var or call).
  AstNodePtr
  parseSimpleTail (AstNodePtr left);

  // additive-expression -> term { addop term }
  AstNodePtr
  parseAdditiveExpression ();

  // term -> factor { mulop factor }
  AstNodePtr
  parseTerm ();

  // factor -> '(' expression ')' | var | call | Num
  AstNodePtr
  parseFactor ();

  // args -> [ expression { ',' expression } ]
  std::vector<AstNodePtr>
  parseArgs ();

  bool
  isRelop () const;

  bool
  isAddop () const;

  bool
  isMulop () const;

private:
  Scanner scanner_;
  Token current_;
};
