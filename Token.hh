/*
  Filename   : Token.hh
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 10/15/2026
  Assignment : 5, RD Parser
  Description: Defines types and tokens
*/

#pragma once

/************************************************************/
// System includes

#include <cstddef>
#include <string>
#include <string_view>

/************************************************************/

enum class TokenType
{
  If,
  Else,
  Int,
  Void,
  Return,
  While,
  Plus,
  Minus,
  Multiply,
  Divide,
  Less,
  LessEqual,
  Greater,
  GreaterEqual,
  Equal,
  NotEqual,
  Assign,
  Semi,
  Comma,
  LParen,
  RParen,
  LBrack,
  RBrack,
  LBrace,
  RBrace,
  Id,
  Num,
  EndOfFile,
  Error
};

struct Token
{
  TokenType type { TokenType::Error };
  std::string lexeme;
  std::size_t line { 1 };
  std::size_t column { 1 };
};

/************************************************************/

std::string_view
tokenToString (TokenType type);
