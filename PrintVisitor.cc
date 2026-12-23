/*
  Filename   : PrintVisitor.cc
  Author     : Sohil Ramani
  Course     : CMSC 435
  Date       : 10/15/2026
  Assignment : 8, Symbol Table
  Description: Visitor that pretty prints the AST
*/

/************************************************************/
// System includes

#include <string>
#include <string_view>
#include <variant>
#include <vector>

/************************************************************/
// Local includes

#include "PrintVisitor.hh"

/************************************************************/
// Private declarations

namespace
{
// Num of spaces per level.
constexpr std::size_t INDENT_WIDTH = 2;

// Return the spelling of a type specifier.
std::string_view
getTypeName (TypeSpecifier type);
}

/************************************************************/

//Printer
PrintVisitor::PrintVisitor (std::ostream& out) : out_ (out)
{
}

/************************************************************/

//Visits node through std::visit. Null prints nothing.
void
PrintVisitor::print (const AstNodePtr& node)
{
  if (node)
  {
    std::visit (*this, node->data);
  }
}

/************************************************************/

// Write the current indent
std::ostream&
PrintVisitor::printIndent ()
{
  out_ << std::string (depth_ * INDENT_WIDTH, ' ');
  return out_;
}

/************************************************************/

//Prints a child one level deeper
void
PrintVisitor::printChild (const AstNodePtr& node)
{
  ++depth_;
  print (node);
  --depth_;
}

/************************************************************/

// Prints each child one level deeper
void
PrintVisitor::printChildren (const std::vector<AstNodePtr>& nodes)
{
  for (const AstNodePtr& node : nodes)
  {
    printChild (node);
  }
}

/************************************************************/

/*
  Prints a "Label:" line one level deeper, then the child beneath it.
*/
void
PrintVisitor::printSection (std::string_view label, const AstNodePtr& node)
{
  ++depth_;
  printIndent () << label << '\n';
  printChild (node);
  --depth_;
}

/************************************************************/

// Print label line one level deeper and the child under it.
void
PrintVisitor::printSection (std::string_view label,
                            const std::vector<AstNodePtr>& nodes)
{
  ++depth_;
  printIndent () << label << '\n';
  printChildren (nodes);
  --depth_;
}

/************************************************************/

// Prints the program + its declarations.
void
PrintVisitor::operator() (const ProgramNode& node)
{
  printIndent () << "ProgramNode:\n";
  printChildren (node.declarations);
}

/************************************************************/

//Prints a variable declaration + its size
void
PrintVisitor::operator() (const VarDeclNode& node)
{
  printIndent () << "VarDeclNode: " << getTypeName (node.type) << ' '
                 << node.identifier;

  if (node.arraySize)
  {
    out_ << '[' << *node.arraySize << ']';
  }

  out_ << '\n';
}

/************************************************************/

// Prints a function declaration + parameters and body
void
PrintVisitor::operator() (const FunDeclNode& node)
{
  printIndent () << "FunDeclNode: " << getTypeName (node.returnType) << ' '
                 << node.identifier << '\n';
  printSection ("Params:", node.params);
  printSection ("Body:", node.body);
}

/************************************************************/

//Prints a parameter declaration, with [] if its an array
void
PrintVisitor::operator() (const ParamDeclNode& node)
{
  printIndent () << "ParamDeclNode: " << getTypeName (node.type) << ' '
                 << node.identifier << (node.isArray ? "[]" : "") << '\n';
}

/************************************************************/

//Prints a block. Empty declaration and statement lists omitted
void
PrintVisitor::operator() (const CompoundStmtNode& node)
{
  printIndent () << "CompoundStmtNode:\n";

  if (!node.localDecls.empty ())
  {
    printSection ("Local Decls:", node.localDecls);
  }

  if (!node.stmtList.empty ())
  {
    printSection ("Statements:", node.stmtList);
  }
}

/************************************************************/

//Prints expression statement.Empty statement has no child
void
PrintVisitor::operator() (const ExprStmtNode& node)
{
  printIndent () << "ExprStmtNode:\n";
  printChild (node.expr);
}

/************************************************************/

//Prints an if statement. Missing else prints no else section
void
PrintVisitor::operator() (const IfStmtNode& node)
{
  printIndent () << "IfStmtNode:\n";
  printSection ("Condition:", node.condition);
  printSection ("Then:", node.thenStmt);

  if (node.elseStmt)
  {
    printSection ("Else:", node.elseStmt);
  }
}

/************************************************************/

//Prints a while loop condition and body
void
PrintVisitor::operator() (const WhileStmtNode& node)
{
  printIndent () << "WhileStmtNode:\n";
  printSection ("Condition:", node.condition);
  printSection ("Body:", node.body);
}

/************************************************************/

//Prints a return statement. Empty return has no child
void
PrintVisitor::operator() (const ReturnStmtNode& node)
{
  printIndent () << "ReturnStmtNode:\n";
  printChild (node.expr);
}

/************************************************************/

//Prints an assignment's left and right sides
void
PrintVisitor::operator() (const AssignExprNode& node)
{
  printIndent () << "AssignExprNode:\n";
  printSection ("LHS:", node.var);
  printSection ("RHS:", node.expression);
}

/************************************************************/

//Prints a binary expression with operator and operands
void
PrintVisitor::operator() (const BinaryExprNode& node)
{
  printIndent () << "BinaryExprNode (" << tokenToString (node.op) << "):\n";
  printChild (node.left);
  printChild (node.right);
}

/************************************************************/

//Prints a variable reference with its index expression
void
PrintVisitor::operator() (const VarExprNode& node)
{
  TypeSpecifier type =
    std::visit ([] (auto* decl) { return decl->type; }, node.declNode);

  printIndent () << "VarExprNode: " << node.identifier << " ("
                 << getTypeName (type) << ")\n";

  if (node.index)
  {
    printSection ("Index:", node.index);
  }
}

/************************************************************/

//Prints a function call + args
void
PrintVisitor::operator() (const CallExprNode& node)
{
  printIndent () << "CallExprNode: " << node.identifier << " ("
                 << getTypeName (node.declNode->returnType) << ")\n";
  printSection ("Args:", node.args);
}

/************************************************************/

//Prints a numeric literal
void
PrintVisitor::operator() (const NumExprNode& node)
{
  printIndent () << "NumExprNode: " << node.value << '\n';
}

/************************************************************/

namespace
{
//Returns the spelling of a type specifier.
std::string_view
getTypeName (TypeSpecifier type)
{
  return type == TypeSpecifier::Int ? "int" : "void";
}
}