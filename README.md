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

## Dependencies

Build and run the compiler in a Unix-like environment (Linux, macOS, or
Windows Subsystem for Linux). You need:

- GNU Make.
- A C++ compiler with C++23 support (the Makefile uses `g++` by default).
- LLVM development libraries and the `llvm-config` command. The compiler uses
  `llvm-config` to find LLVM headers and libraries.
- Clang, available as `clang` on your `PATH`. The compiler invokes it to link
  generated LLVM IR with `Runtime.c`.

On Debian or Ubuntu, install the packages with:

```sh
sudo apt update
sudo apt install build-essential clang llvm-dev
```

Check that the commands are available before building:

```sh
g++ --version
make --version
llvm-config --version
clang --version
```

Use an LLVM development package that provides `llvm-config`, and make sure
`clang` is on your `PATH`. If `llvm-config` is installed under a versioned
name or outside your `PATH`, set `LLVM_CONFIG` to its executable path when
running Make, for example `make LLVM_CONFIG=/usr/bin/llvm-config-XX`.

## Build and run

Run these commands from the repository directory containing the Makefile,
`Runtime.c`, and sample `.cm` files:

```sh
make
```

This builds the `CMinus` compiler. Compile a sample program by passing its
source file:

```sh
./CMinus Math.cm
```

For a successful compile, the compiler writes `Math.ast` (the printed
abstract syntax tree), `Math.ll` (LLVM IR), and a native executable named
`Math`. The source file must be readable from the current directory or given
with a path. The compiler uses the current directory's `Runtime.c` when
building the executable.

Run the generated executable separately. `Math.cm` reads two integers using
`input()`, so provide them on standard input:

```sh
printf '48\n18\n' | ./Math
```

`input()` reads integers from standard input, and `output()` writes results
to standard output. The other included samples can be compiled and run in
the same way. `Primes.cm` expects one integer; `Sort.cm` expects ten:

```sh
./CMinus Primes.cm
printf '30\n' | ./Primes

./CMinus Sort.cm
printf '8\n3\n7\n1\n9\n2\n6\n4\n10\n5\n' | ./Sort
```

To remove generated object files, the compiler binary, intermediate output,
and executables corresponding to the sample `.cm` files, run:

```sh
make clean
```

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
