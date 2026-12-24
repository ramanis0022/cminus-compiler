/*
  Filename   : Scanner.cc
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 10/26/2026
  Assignment : 6, AST
  Description: Scanner implementation
*/

/************************************************************/
// System includes

#include <cctype>
#include <cstdio>
#include <unordered_map>
#include <utility>

/************************************************************/
// Local includes

#include "Scanner.hh"

/************************************************************/
// Private declarations

namespace
{
const std::unordered_map<std::string, TokenType> KEYWORDS {
  { "if", TokenType::If },         { "else", TokenType::Else },
  { "int", TokenType::Int },       { "void", TokenType::Void },
  { "return", TokenType::Return }, { "while", TokenType::While }
};
}

/************************************************************/

/*
  Initializes a scanner with the source text to scan.
*/
Scanner::Scanner (std::string source)
    : source_ (std::move (source))
{
}

/************************************************************/

/*
  Returns the next character without advancing the scanner.
*/
int
Scanner::peek () const
{
  if (cursor_ >= source_.size ())
    return EOF;

  return static_cast<unsigned char> (source_[cursor_]);
}

/************************************************************/

/*
  Returns the next character and advances the scanner position.
*/
int
Scanner::advance ()
{
  if (cursor_ >= source_.size ())
    return EOF;

  char character = source_[cursor_];
  ++cursor_;

  if (character == '\n')
  {
    ++line_;
    column_ = 1;
  }
  else
  {
    ++column_;
  }

  return static_cast<unsigned char> (character);
}

/************************************************************/

/*
  Scans and returns the next token, skips whitespace and comments.
*/
Token
Scanner::scanNext ()
{
  while (true)
  {
    if (std::isspace (peek ()))
    {
      advance ();
      continue;
    }

    if (peek () == '/' && cursor_ + 1 < source_.size () &&
        source_[cursor_ + 1] == '*')
    {
      advance ();
      advance ();

      while (true)
      {
        if (peek () == EOF)
          return { TokenType::Error, "Unterminated comment", line_, column_ };

        if (peek () == '*' && cursor_ + 1 < source_.size () &&
            source_[cursor_ + 1] == '/')
        {
          advance ();
          advance ();
          break;
        }
        advance ();
      }

      continue;
    }

    break;
  }

  std::size_t startLine = line_;
  std::size_t startColumn = column_;
  int character = peek ();

  if (character == EOF)
    return { TokenType::EndOfFile, "", startLine, startColumn };

  if (std::isalpha (character))
  {
    std::string lexeme;

    while (std::isalpha (peek ()))
      lexeme += static_cast<char> (advance ());

    auto iterator = KEYWORDS.find (lexeme);

    if (iterator != KEYWORDS.end ())
      return { iterator->second, lexeme, startLine, startColumn };

    return { TokenType::Id, lexeme, startLine, startColumn };
  }

  if (std::isdigit (character))
  {
    std::string lexeme;

    while (std::isdigit (peek ()))
      lexeme += static_cast<char> (advance ());

    return { TokenType::Num, lexeme, startLine, startColumn };
  }

  switch (advance ())
  {
    case '+':
      return { TokenType::Plus, "+", startLine, startColumn };

    case '-':
      return { TokenType::Minus, "-", startLine, startColumn };

    case '*':
      return { TokenType::Multiply, "*", startLine, startColumn };

    case '/':
      return { TokenType::Divide, "/", startLine, startColumn };

    case ';':
      return { TokenType::Semi, ";", startLine, startColumn };

    case ',':
      return { TokenType::Comma, ",", startLine, startColumn };

    case '(':
      return { TokenType::LParen, "(", startLine, startColumn };

    case ')':
      return { TokenType::RParen, ")", startLine, startColumn };

    case '[':
      return { TokenType::LBrack, "[", startLine, startColumn };

    case ']':
      return { TokenType::RBrack, "]", startLine, startColumn };

    case '{':
      return { TokenType::LBrace, "{", startLine, startColumn };

    case '}':
      return { TokenType::RBrace, "}", startLine, startColumn };

    case '<':
      if (peek () == '=')
      {
        advance ();

        return { TokenType::LessEqual, "<=", startLine, startColumn };
      }

      return { TokenType::Less, "<", startLine, startColumn };

    case '>':
      if (peek () == '=')
      {
        advance ();

        return { TokenType::GreaterEqual, ">=", startLine, startColumn };
      }

      return { TokenType::Greater, ">", startLine, startColumn };

    case '=':
      if (peek () == '=')
      {
        advance ();

        return { TokenType::Equal, "==", startLine, startColumn };
      }

      return { TokenType::Assign, "=", startLine, startColumn };

    case '!':
      if (peek () == '=')
      {
        advance ();

        return { TokenType::NotEqual, "!=", startLine, startColumn };
      }

      return { TokenType::Error, "!", startLine, startColumn };

    default:
      return { TokenType::Error,
               std::string (1, static_cast<char> (character)),
               startLine,
               startColumn };
  }
}
