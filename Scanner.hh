/*
  Filename   : Scanner.hh
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 10/26/2026
  Assignment : 6, AST
  Description: Scanner declaration
*/

#pragma once

/************************************************************/
// System includes

#include <cstddef>
#include <string>

/************************************************************/
// Local includes

#include "Token.hh"

/************************************************************/

class Scanner
{
public:
  explicit Scanner (std::string source);

  Token
  scanNext ();

private:
  // Return the character at the current position without advancing.
  int
  peek () const;

  // Return the current character and advance the scanner position.
  int
  advance ();

private:
  std::string source_;
  std::size_t cursor_ { 0 };
  std::size_t line_ { 1 };
  std::size_t column_ { 1 };
};
