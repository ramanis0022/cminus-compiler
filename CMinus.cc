/*
  Filename   : CMinus.cc
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 12/2/2026
  Assignment : 10, Code Generation
  Description: Reads source from a .cm file or standard input, parses it,
               checks symbols, and generates LLVM IR plus an executable.
*/

/************************************************************/
// System includes

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>
/************************************************************/
// Local includes

#include "CodeGenVisitor.hh"
#include "Parser.hh"
#include "PrintVisitor.hh"
#include "Scanner.hh"
#include "SymbolTableVisitor.hh"

/************************************************************/

namespace
{
// Return the supplied text
std::string
quoteText (const std::string& text);

// Print a parse error
void
printParseError (const ParseError& error);
}

/************************************************************/

/*
  Reads source from a file or input
 
  Reports errors to standard error.
*/
int
main (int argc, char* argv[])
{
  std::string source;
  std::string baseName = "Default";
  std::optional<std::string> path;

  // Flags "--"__ are accepted but ignored.
  for (int index = 1; index < argc; ++index)
  {
    std::string argument = argv[index];

    if (argument.rfind ("--", 0) == 0)
    {
      continue;
    }

    if (path)
    {
      std::cerr << "Usage: ./CMinus [ --flags ]* [ Program.cm ]\n";
      return 1;
    }

    path = argument;
  }

  if (path)
  {
    std::ifstream input (*path);

    if (!input)
    {
      std::cerr << "Unable to open file: " << *path << '\n';
      return 1;
    }

    std::ostringstream buffer;
    buffer << input.rdbuf ();
    source = buffer.str ();

    // __.cm to __.ast, written to the files.
    baseName = std::filesystem::path (*path).stem ().string ();
  }
  else
  {
    std::ostringstream buffer;
    buffer << std::cin.rdbuf ();
    source = buffer.str ();
  }

  const std::string astName = baseName + ".ast";
  const std::string irName = baseName + ".ll";

  AstNodePtr root;

  // Declared outside the try, must outlive printing and code generation.
  SymbolTableVisitor symbols;

  try
  {
    Parser parser{Scanner (source)};
    root = parser.parse ();

    symbols.visit (root);
  }
  catch (const ParseError& error)
  {
    printParseError (error);
    return 1;
  }
  catch (const SemanticError& error)
  {
    std::cerr << "Compilation Error\n"
              << "  Semantic Error [Line " << error.line () << ", Col "
              << error.column () << "]\n"
              << "    " << error.message () << '\n';
    return 1;
  }
  catch (const ScanError& error)
  {
    std::cerr << "Compilation Error\n"
              << "  Scan Error [Line " << error.line () << ", Col "
              << error.column () << "]\n"
              << "    " << error.message () << '\n';
    return 1;
  }

  //No .ast file exists on error.
  std::ofstream output (astName);

  if (!output)
  {
    std::cerr << "Unable to write file: " << astName << '\n';
    return 1;
  }

  PrintVisitor printer (output);
  printer.print (root);
  output.close ();

  // Generate LLVM IR.
  CodeGenVisitor generator;

  try
  {
    generator.codeGen (root);
  }
  catch (const std::exception& error)
  {
    std::cerr << "Code generation error: " << error.what () << '\n';
    return 1;
  }

  std::ofstream irOutput (irName);

  if (!irOutput)
  {
    std::cerr << "Unable to write file: " << irName << '\n';
    return 1;
  }

  generator.printIR (irOutput);
  irOutput.close ();

  // Build the executable from the IR and the runtime.
  const std::string command = "clang " + irName + " Runtime.c -o " + baseName;

  if (std::system (command.c_str ()) != 0)
  {
    std::cerr << "clang failed to build: " << baseName << '\n';
    return 1;
  }

  std::cout << "Valid!\n"
            << "  AST output: " << astName << '\n'
            << "  IR output:  " << irName << '\n'
            << "  Executable: " << baseName << '\n';

  return 0;
}

/************************************************************/

namespace
{

// Return the supplied text
std::string
quoteText (const std::string& text)
{
  return "'" + text + "'";
}

/************************************************************/

// Print a parse error
void
printParseError (const ParseError& error)
{
  std::cerr << "Compilation Error\n"
            << "  Parse Error [Line " << error.line () << ", Col "
            << error.column () << "]\n"
            << "    Expected { ";

  const std::vector<TokenType>& expected = error.expected ();

  for (std::size_t index = 0; index < expected.size (); ++index)
  {
    if (index != 0)
    {
      std::cerr << ", ";
    }

    std::cerr << quoteText (std::string (tokenToString (expected[index])));
  }

  std::cerr << " } but got " << quoteText (error.actual ()) << '\n';
}
}