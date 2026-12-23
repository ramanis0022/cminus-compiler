# C- Compiler

A compiler for a small C-like language, developed for Compiler
Construction at Millersville University. This repository captures the
coursework's final compiler milestone: compiling C- source programs through
scanning, parsing, semantic symbol lookup, and LLVM code generation.

## What it does

The compiler reads a `.cm` source file, builds and prints an abstract syntax
tree, generates LLVM IR, and invokes Clang with the supplied runtime to build
an executable. The included `Math.cm`, `Primes.cm`, and `Sort.cm` files are
sample C- programs.

The implementation includes:

- A scanner and recursive-descent parser with source-positioned diagnostics.
- An AST and an AST-printing visitor.
- Scoped symbol tables for variables, parameters, functions, and the built-in
  `input()` and `output()` functions.
- LLVM IR generation for declarations, expressions, control flow, and
  function calls.
- A small runtime that implements the built-in input and output functions.

## Build and run

Requirements: a C++23 compiler, GNU Make, LLVM development libraries with
`llvm-config`, and Clang.

```sh
make
./CMinus Math.cm
```

The compiler writes `Math.ast` and `Math.ll`, then creates an executable named
`Math`. Run that executable to execute the sample program. `input()` reads
integers from standard input and `output()` writes results to standard output.

## How the project evolved

The CMSC 435 assignments build compiler knowledge from smaller experiments
toward a complete compiler.

1. Python bytecode and hybrid implementation
   systems, a tiny register-machine interpreter, then regular expressions and
   shell scripting introduced execution models and text processing.
2. A hand-written lexer introduced
   object-oriented scanning and tokenization.
3. Recursive-descent parsing was applied first
   to a general grammar and then to the C- language.
4. The parser was extended to construct an
   abstract syntax tree, separating program structure from source text.
5. Bison and expression
   grammars explored parser-driven translation as another parsing approach.
6. Scoped symbol lookup was added to the C-
   compiler to resolve declarations and uses.
7. The final stage in this repository
   walks the AST to emit LLVM IR and links it with the runtime to produce
   native executables.

The repository is the final implementation rather than a full archive
of each intermediate step. The progression above describes the general timeline
sequence that led to the final project.
## Current limitations

Semantic checking is incomplete. In particular, some invalid programs, such
as using a `void` value as a variable or calling a function with the wrong
number of arguments, may not be rejected before code generation.
