# 🐚 UNIX Command Line (CLI) Shell

A modular command line interface (CLI) shell implemented in C. Unlike typical split-string shells, this shell builds a full compiler-style front-end, featuring a custom lexical analyzer (tokenizer) and recursive descent parser that constructs an Abstract Syntax Tree (AST) for robust execution.

## 🚀 Key Features

* **Abstract Syntax Tree (AST) Architecture**: Implements a complete AST compiler-style command representation supporting atomic commands, pipes, sequences, and background execution blocks.
* **Logical Command Sequencing & Operators**: Parses command lines containing logical separators and operators (`;`, `&` background execution).
* **Multi-Stage Piping & Redirection**: Handles multiple pipes (`cmd1 | cmd2 | cmd3`) and standard file redirection (`<` input, `>` output, `>>` output append) by manipulating Unix file descriptors.
* **Job Control & Background Tasks**: Launches commands in the background using the `&` operator, managing active background job state tables and dynamically notifying on process completion.
* **Exotic Intrinsics & Custom Commands**:
  * `hop`: A `cd` replacement with shortcuts (e.g. `~`, `-`, `.`, `..`).
  * `reveal`: An `ls` clone displaying detailed directory attributes (file permissions, size, owner, modification time).
  * `activities`: Lists all active, stopped, and background processes launched by the shell.
  * `ping`: Sends signals to processes by PID to check statuses or trigger termination.
* **Signal Handling & Group Isolation**: Traps and forwards key signals (`Ctrl-C`, `Ctrl-Z`, `Ctrl-D`), establishing proper foreground/background process groups to prevent execution crashes.

## 🛠️ Build and Run

To compile and launch the shell on a Unix-like environment:

```bash
make
./bin/shell
```

## 📁 Code Structure

* `src/shell.c`: The shell main execution loop, reading inputs and coordinating AST execution.
* `src/parsing.c`: The lexical tokenizer and recursive descent parser.
* `src/background.c`: Job tables and asynchronous background execution.
* `src/command_piping.c`: Setup for piping channels and FD redirection.
* `src/exotics.c`: Custom commands (`activities`, `ping`, signals).
* `src/hop.c` / `src/reveal.c`: System-level implementations of path routing and folder listing.
* `include/`: Header definitions (`header.h`, `function.h`).
