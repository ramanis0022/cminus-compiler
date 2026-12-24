/*
  Filename   : Parser.cc
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 11/9/2026
  Assignment : 8, Symbol Table
  Description: Predictive RD Parser for C-
*/

/************************************************************/
// System includes
#include <stdexcept>
#include <string>
#include <utility>

/************************************************************/
// Local includes

#include "Parser.hh"

/************************************************************/
// Private helpers

namespace
{
// Moves a node into a heap AstNode.
template<typename T>
AstNodePtr
wrapNode (T&& node)
{
  return std::make_unique<AstNode> (std::forward<T> (node));
}

// Builds VarExprNode
AstNodePtr
makeVar (const Token& id, AstNodePtr index)
{
  VarExprNode var;
  var.identifier = id.lexeme;
  var.index = std::move (index);
  var.line = id.line;
  var.column = id.column;
  return wrapNode (std::move (var));
}

// Builds BinaryExprNode.
AstNodePtr
makeBinary (TokenType op, AstNodePtr left, AstNodePtr right)
{
  BinaryExprNode binary { op, std::move (left), std::move (right) };
  return wrapNode (std::move (binary));
}

// Converts a Num token's digits to an int
int
convertToInt (const Token& token)
{
  try
  {
    return std::stoi (token.lexeme);
  }
  catch (const std::out_of_range&)
  {
    throw ScanError (Token { TokenType::Error,
                             "Integer literal out of range",
                             token.line,
                             token.column });
  }
}
}

/************************************************************/

// Initializes a parse error with location and expected + actual tokens.
ParseError::ParseError (std::size_t line,
                        std::size_t column,
                        std::vector<TokenType> expected,
                        std::string actual)
    : std::runtime_error ("Parse error"),
      line_ (line),
      column_ (column),
      expected_ (std::move (expected)),
      actual_ (std::move (actual))
{
}

// Returns the line there's an error on
std::size_t
ParseError::line () const noexcept
{
  return line_;
}

// Returns the column there's an error on
std::size_t
ParseError::column () const noexcept
{
  return column_;
}

// Returns expected token at the error location.
const std::vector<TokenType>&
ParseError::expected () const noexcept
{
  return expected_;
}

// Returns actual token text at the error location.
const std::string&
ParseError::actual () const noexcept
{
  return actual_;
}

/************************************************************/

// Initializes a scan error from the scanner's error token.
ScanError::ScanError (const Token& token)
    : std::runtime_error ("Scan error"),
      line_ (token.line),
      column_ (token.column),
      message_ (token.lexeme)
{
}

// Returns the line where the scan error occurred.
std::size_t
ScanError::line () const noexcept
{
  return line_;
}

// Returns the column where the scan error occurred.
std::size_t
ScanError::column () const noexcept
{
  return column_;
}

// Returns the scanner's error message.
const std::string&
ScanError::message () const noexcept
{
  return message_;
}

/************************************************************/
/*
  Initializes the parser with a scanner and reads its first token.

  ScanError if the first token cannot be scanned.
*/
Parser::Parser (Scanner scanner)
    : scanner_ (std::move (scanner)),
      current_ (scanner_.scanNext ())
{
  if (current_.type == TokenType::Error)
    throw ScanError (current_);
}

/*
  Starts parsing; returns the root
*/
AstNodePtr
Parser::parse ()
{
  AstNodePtr program = parseProgram ();
  match (TokenType::EndOfFile);
  return program;
}

/*
  Save the current token then read the next
*/
Token
Parser::advance ()
{
  Token previous = current_;
  current_ = scanner_.scanNext ();

  if (current_.type == TokenType::Error)
    throw ScanError (current_);

  return previous;
}

/*
  Consume one required token or report the expected and actual tokens.
*/
Token
Parser::match (TokenType expected)
{
  if (!check (expected))
    fail ({ expected });

  return advance ();
}

/*
  Tests the current token without consuming it.
*/
bool
Parser::check (TokenType type) const
{
  return current_.type == type;
}

/*
  Throws a syntax error with a set of expected token types.
*/
[[noreturn]]
void
Parser::fail (std::initializer_list<TokenType> expected) const
{
  fail (std::vector<TokenType> (expected));
}

/*
  The token's lexeme is used for the actual token display

  while token names used for the expected-token set.
*/
[[noreturn]]
void
Parser::fail (std::vector<TokenType> expected) const
{
  std::string actual = current_.lexeme;

  if (actual.empty ())
    actual = std::string (tokenToString (current_.type));

  throw ParseError (
    current_.line, current_.column, std::move (expected), std::move (actual));
}

/*
  program -> declaration { declaration }
*/
AstNodePtr
Parser::parseProgram ()
{
  if (!check (TokenType::Int) && !check (TokenType::Void))
    fail ({ TokenType::Int, TokenType::Void });

  ProgramNode program;

  do
  {
    program.declarations.push_back (parseDecl ());
  } while (check (TokenType::Int) || check (TokenType::Void));

  return wrapNode (std::move (program));
}

/*
  declaration -> type-specifier Id ( '(' params ')' compound-stmt
                                  | [ '[' Num ']' ] ';' )
*/
AstNodePtr
Parser::parseDecl ()
{
  TypeSpecifier type = parseTypeSpec ();
  Token id = match (TokenType::Id);

  if (check (TokenType::LParen))
  {
    match (TokenType::LParen);

    FunDeclNode function {};
    function.returnType = type;
    function.identifier = id.lexeme;
    function.line = id.line;
    function.column = id.column;
    function.params = parseParams ();
    match (TokenType::RParen);
    function.body = parseCompoundStmt ();

    return wrapNode (std::move (function));
  }

  return parseVarDeclTail (type, id);
}

/*
  [ '[' Num ']' ] ';'
*/
AstNodePtr
Parser::parseVarDeclTail (TypeSpecifier type, const Token& id)
{
  VarDeclNode var {};
  var.type = type;
  var.identifier = id.lexeme;
  var.line = id.line;
  var.column = id.column;

  if (check (TokenType::LBrack))
  {
    match (TokenType::LBrack);
    var.arraySize = convertToInt (match (TokenType::Num));
    match (TokenType::RBrack);
  }

  match (TokenType::Semi);

  return wrapNode (std::move (var));
}

/*
  type-specifier -> 'int' | 'void'
*/
TypeSpecifier
Parser::parseTypeSpec ()
{
  if (check (TokenType::Int))
  {
    advance ();
    return TypeSpecifier::Int;
  }

  if (check (TokenType::Void))
  {
    advance ();
    return TypeSpecifier::Void;
  }

  fail ({ TokenType::Int, TokenType::Void });
}

/*
  params -> 'void' | param { ',' param }

  void -> empty list
*/
std::vector<AstNodePtr>
Parser::parseParams ()
{
  std::vector<AstNodePtr> params;

  if (check (TokenType::Void))
  {
    match (TokenType::Void);
    return params;
  }

  params.push_back (parseParam ());

  while (check (TokenType::Comma))
  {
    match (TokenType::Comma);
    params.push_back (parseParam ());
  }

  return params;
}

/*
  param -> type-specifier Id [ '[' ']' ]
*/
AstNodePtr
Parser::parseParam ()
{
  ParamDeclNode param {};
  param.type = parseTypeSpec ();
  Token id = match (TokenType::Id);
  param.identifier = id.lexeme;
  param.line = id.line;
  param.column = id.column;

  if (check (TokenType::LBrack))
  {
    match (TokenType::LBrack);
    match (TokenType::RBrack);
    param.isArray = true;
  }

  return wrapNode (std::move (param));
}

/*
  compound-stmt -> '{' { var-declaration } { statement } '}'
*/
AstNodePtr
Parser::parseCompoundStmt ()
{
  match (TokenType::LBrace);

  CompoundStmtNode compound;

  while (check (TokenType::Int) || check (TokenType::Void))
    compound.localDecls.push_back (parseVarDecl ());

  while (!check (TokenType::RBrace) && !check (TokenType::EndOfFile))
    compound.stmtList.push_back (parseStatement ());

  match (TokenType::RBrace);

  return wrapNode (std::move (compound));
}

/*
  var-declaration -> type-specifier Id [ '[' Num ']' ] ';'
*/
AstNodePtr
Parser::parseVarDecl ()
{
  TypeSpecifier type = parseTypeSpec ();
  Token id = match (TokenType::Id);

  return parseVarDeclTail (type, id);
}

/*
  statement -> expression-stmt | compound-stmt | selection-stmt
             | iteration-stmt | return-stmt
*/
AstNodePtr
Parser::parseStatement ()
{
  if (check (TokenType::LBrace))
    return parseCompoundStmt ();

  if (check (TokenType::If))
    return parseSelectionStmt ();

  if (check (TokenType::While))
    return parseIterationStmt ();

  if (check (TokenType::Return))
    return parseReturnStmt ();

  if (check (TokenType::Semi) || check (TokenType::Id) ||
      check (TokenType::LParen) || check (TokenType::Num))
  {
    return parseExpressionStmt ();
  }

  fail ({ TokenType::LBrace,
          TokenType::If,
          TokenType::While,
          TokenType::Return,
          TokenType::Semi,
          TokenType::Id,
          TokenType::LParen,
          TokenType::Num });
}

/*
  expression-stmt -> [ expression ] ';'

  empty ->null
*/
AstNodePtr
Parser::parseExpressionStmt ()
{
  ExprStmtNode stmt;

  if (!check (TokenType::Semi))
    stmt.expr = parseExpression ();

  match (TokenType::Semi);

  return wrapNode (std::move (stmt));
}

/*
  selection-stmt -> 'if' '(' expression ')' statement [ 'else' statement ]

  missing else -> no elseStmt
*/
AstNodePtr
Parser::parseSelectionStmt ()
{
  IfStmtNode stmt;

  match (TokenType::If);
  match (TokenType::LParen);
  stmt.condition = parseExpression ();
  match (TokenType::RParen);
  stmt.thenStmt = parseStatement ();

  if (check (TokenType::Else))
  {
    match (TokenType::Else);
    stmt.elseStmt = parseStatement ();
  }

  return wrapNode (std::move (stmt));
}

/*
  iteration-stmt -> 'while' '(' expression ')' statement
*/
AstNodePtr
Parser::parseIterationStmt ()
{
  WhileStmtNode stmt;

  match (TokenType::While);
  match (TokenType::LParen);
  stmt.condition = parseExpression ();
  match (TokenType::RParen);
  stmt.body = parseStatement ();

  return wrapNode (std::move (stmt));
}

/*
  return-stmt -> 'return' [ expression ] ';'

*/
AstNodePtr
Parser::parseReturnStmt ()
{
  ReturnStmtNode stmt;

  match (TokenType::Return);

  if (!check (TokenType::Semi))
    stmt.expr = parseExpression ();

  match (TokenType::Semi);

  return wrapNode (std::move (stmt));
}

/*
  expression -> Id expression-id-tail | simple-expression
*/
AstNodePtr
Parser::parseExpression ()
{
  if (!check (TokenType::Id))
    return parseSimpleExpression ();

  Token id = match (TokenType::Id);

  if (check (TokenType::LBrack))
  {
    match (TokenType::LBrack);
    AstNodePtr index = parseExpression ();
    match (TokenType::RBrack);

    AstNodePtr var = makeVar (id, std::move (index));

    if (check (TokenType::Assign))
    {
      match (TokenType::Assign);

      AssignExprNode assign;
      assign.var = std::move (var);
      assign.expression = parseExpression ();

      return wrapNode (std::move (assign));
    }

    return parseSimpleTail (std::move (var));
  }

  if (check (TokenType::LParen))
  {
    match (TokenType::LParen);

    CallExprNode call;
    call.identifier = id.lexeme;
    call.line = id.line;
    call.column = id.column;
    call.args = parseArgs ();
    match (TokenType::RParen);

    return parseSimpleTail (wrapNode (std::move (call)));
  }

  if (check (TokenType::Assign))
  {
    match (TokenType::Assign);

    AssignExprNode assign;
    assign.var = makeVar (id, nullptr);
    assign.expression = parseExpression ();

    return wrapNode (std::move (assign));
  }

  return parseSimpleTail (makeVar (id, nullptr));
}

/*
  simple-expression -> additive-expression [ relop additive-expression ]
*/
AstNodePtr
Parser::parseSimpleExpression ()
{
  AstNodePtr left = parseAdditiveExpression ();

  if (isRelop ())
  {
    TokenType op = advance ().type;
    AstNodePtr right = parseAdditiveExpression ();

    return makeBinary (op, std::move (left), std::move (right));
  }

  return left;
}

/*
  simple-tail -> { mulop factor } { addop term } [ relop additive-expression ]
*/
AstNodePtr
Parser::parseSimpleTail (AstNodePtr left)
{
  while (isMulop ())
  {
    TokenType op = advance ().type;
    AstNodePtr right = parseFactor ();
    left = makeBinary (op, std::move (left), std::move (right));
  }

  while (isAddop ())
  {
    TokenType op = advance ().type;
    AstNodePtr right = parseTerm ();
    left = makeBinary (op, std::move (left), std::move (right));
  }

  if (isRelop ())
  {
    TokenType op = advance ().type;
    AstNodePtr right = parseAdditiveExpression ();
    left = makeBinary (op, std::move (left), std::move (right));
  }

  return left;
}

/*
  additive-expression -> term { addop term }
*/
AstNodePtr
Parser::parseAdditiveExpression ()
{
  AstNodePtr left = parseTerm ();

  while (isAddop ())
  {
    TokenType op = advance ().type;
    AstNodePtr right = parseTerm ();
    left = makeBinary (op, std::move (left), std::move (right));
  }

  return left;
}

/*
  term -> factor { mulop factor }
*/
AstNodePtr
Parser::parseTerm ()
{
  AstNodePtr left = parseFactor ();

  while (isMulop ())
  {
    TokenType op = advance ().type;
    AstNodePtr right = parseFactor ();
    left = makeBinary (op, std::move (left), std::move (right));
  }

  return left;
}

/*
  factor -> '(' expression ')' | var | call | Num
*/
AstNodePtr
Parser::parseFactor ()
{
  if (check (TokenType::LParen))
  {
    match (TokenType::LParen);
    AstNodePtr inner = parseExpression ();
    match (TokenType::RParen);

    return inner;
  }

  if (check (TokenType::Id))
  {
    Token id = match (TokenType::Id);

    if (check (TokenType::LParen))
    {
      match (TokenType::LParen);

      CallExprNode call;
      call.identifier = id.lexeme;
      call.line = id.line;
      call.column = id.column;
      call.args = parseArgs ();
      match (TokenType::RParen);

      return wrapNode (std::move (call));
    }

    if (check (TokenType::LBrack))
    {
      match (TokenType::LBrack);
      AstNodePtr index = parseExpression ();
      match (TokenType::RBrack);

      return makeVar (id, std::move (index));
    }

    return makeVar (id, nullptr);
  }

  if (check (TokenType::Num))
  {
    NumExprNode num { convertToInt (match (TokenType::Num)) };
    return wrapNode (std::move (num));
  }

  fail ({ TokenType::LParen, TokenType::Id, TokenType::Num });
}

/*
  args -> [ expression { ',' expression } ]
*/
std::vector<AstNodePtr>
Parser::parseArgs ()
{
  std::vector<AstNodePtr> args;

  if (check (TokenType::RParen))
    return args;

  args.push_back (parseExpression ());

  while (check (TokenType::Comma))
  {
    match (TokenType::Comma);
    args.push_back (parseExpression ());
  }

  return args;
}

/*
  relop -> '<' | '<=' | '>' | '>=' | '==' | '!='
*/
bool
Parser::isRelop () const
{
  return check (TokenType::Less) || check (TokenType::LessEqual) ||
         check (TokenType::Greater) || check (TokenType::GreaterEqual) ||
         check (TokenType::Equal) || check (TokenType::NotEqual);
}

/*
  addop -> '+' | '-'
*/
bool
Parser::isAddop () const
{
  return check (TokenType::Plus) || check (TokenType::Minus);
}

/*
  mulop -> '*' | '/'
*/
bool
Parser::isMulop () const
{
  return check (TokenType::Multiply) || check (TokenType::Divide);
}