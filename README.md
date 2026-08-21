*This project has been created as part of the 42 curriculum by chan, mkim2.*

# Minishell

## Description

Minishell is a simplified reimplementation of a Unix shell, built as a 42 School
project. The goal is to understand, from the ground up, how a shell like `bash`
actually works: how it reads a command line, interprets it, and turns it into
running processes by talking directly to the kernel.

The project is split into two cooperating parts:

- **Parsing** (lexer, parser, syntax checking, variable expansion) — turns the
  raw text the user types into a structured representation of the command(s).
- **Execution** (process management, redirections, pipes, builtins, signals) —
  takes that structured representation and actually runs it, using `fork`,
  `execve`, `pipe`, `dup2` and related system calls.

Minishell implements a REPL (Read–Eval–Print–Loop): it repeatedly reads a line
with `readline`, parses and expands it, executes it (as a builtin or as an
external program found via `PATH` or a relative/absolute path), and loops back
to read the next line — while behaving like `bash` for the features covered by
the subject.

### What Minishell implements

- A REPL loop with `readline` and command history (history is not updated
  during heredoc input, per the subject).
- A lexer/parser that tokenizes the input, builds one or more command
  structures (linked by pipes), and checks basic syntax errors.
- Single (`'`) and double (`"`) quote handling: single quotes suppress all
  interpretation of their content; double quotes suppress all interpretation
  except `$` (variable expansion).
- Environment variable expansion (`$VAR`) and exit-status expansion (`$?`).
- Redirections: `<` (input), `>` (output, truncate), `>>` (output, append),
  and `<<` (heredoc, reads until a line matching the delimiter is seen).
- Pipes (`|`), connecting the output of each command in a pipeline to the
  input of the next, for any number of chained commands.
- Execution of external programs, found either via the `PATH` environment
  variable or via a relative/absolute path containing `/`.
- Seven builtins, implemented to run without forking when they are not part
  of a pipeline (since they must mutate the shell's own state):
  `echo` (with `-n`), `cd` (relative or absolute path only), `pwd`, `export`,
  `unset`, `env`, and `exit`.
- Signal handling matching `bash`'s interactive behavior:
  - `Ctrl-C` (`SIGINT`): prints a new prompt on a new line.
  - `Ctrl-D` (`EOF`): exits the shell.
  - `Ctrl-\` (`SIGQUIT`): does nothing at the prompt (and behaves like `bash`
    while a foreground command is running).
- Correct `$?` tracking, including after signals (e.g. `130` after `SIGINT`).

This project intentionally does **not** implement features outside the 42
subject's scope, such as `&&`/`||`, wildcards, or command substitution.

---

## Instructions

### Compilation

```bash
make
```

Other available targets:

```bash
make clean   # remove object files
make fclean  # remove object files and the minishell binary
make re      # fclean + rebuild from scratch
```

The project links against `readline` (`-lreadline`), which must be available
on the system.

### Execution

```bash
./minishell
```

You will get a `minishell$` prompt, similar to `bash`.

---

## Usage Examples

### Simple commands

```bash
minishell$ /bin/ls
Makefile  includes  srcs  minishell

minishell$ ls -l
total 12
drwxr-xr-x  2 user user 4096 srcs
...

minishell$ ./minishell
minishell$ exit
```

Commands are resolved either via `PATH` (`ls`) or directly when a `/` is
present (`/bin/ls`, `./minishell`), including relative paths (`../a.out`).

### Builtins

**`echo` (with `-n`)**
```bash
minishell$ echo hello world
hello world
minishell$ echo -n hello
helloishell$ echo $?
0
```

**`pwd` / `cd`**
```bash
minishell$ pwd
/home/mkim2/minishell
minishell$ cd /tmp
minishell$ pwd
/tmp
minishell$ cd ..
minishell$ pwd
/
minishell$ cd nonexistent_dir
minishell: cd: nonexistent_dir: No such file or directory
```

**`export` / `unset` / `env`**
```bash
minishell$ export MY_VAR=hello
minishell$ echo $MY_VAR
hello
minishell$ export
declare -x MY_VAR="hello"
declare -x PATH="/usr/bin:/bin"
...
minishell$ unset MY_VAR
minishell$ echo $MY_VAR

minishell$ env
PATH=/usr/bin:/bin
HOME=/home/mkim2
...
```

**`exit`**
```bash
minishell$ exit 42
exit
$ echo $?
42
```

### Redirections

```bash
minishell$ echo hello > out.txt
minishell$ cat < out.txt
hello

minishell$ echo world >> out.txt
minishell$ cat < out.txt
hello
world

minishell$ cat << EOF
> first line
> second line
> EOF
first line
second line
```

### Pipes

```bash
minishell$ ls | wc -l
9

minishell$ cat out.txt | grep hello
hello

minishell$ ls | grep .c | sort | wc -l
6

minishell$ ls nonexistent_file | wc -l
ls: cannot access 'nonexistent_file': No such file or directory
0
```

The final `$?` of a pipeline reflects the **last** command in the chain, as
in `bash`.

### Quotes and variable expansion

```bash
minishell$ echo 'hello $USER and | pipes are ignored'
hello $USER and | pipes are ignored

minishell$ echo "hello $USER"
hello mkim2

minishell$ echo "spaces   and ; semicolons stay literal"
spaces   and ; semicolons stay literal
```

### Exit status (`$?`)

```bash
minishell$ /bin/ls /nonexistent
ls: cannot access '/nonexistent': No such file or directory
minishell$ echo $?
2

minishell$ echo hi
hi
minishell$ echo $?
0
```

### Signals (interactive behavior, matching `bash`)

```bash
minishell$ sleep 100
^C
minishell$ echo $?
130

minishell$ cat
(Ctrl-D on an empty line)
minishell$

minishell$
(Ctrl-\ at an empty prompt: nothing happens)
```

---

## Project Structure

### Parsing (`srcs/lexer`, `srcs/parser`, `srcs/syntax`, `srcs/expand`)

- **Lexer** — splits the raw input line into tokens (words, pipes,
  redirection operators), tracking quote type per token.
- **Parser** — walks the token list and builds one `t_cmd` per command
  (connected via a linked list when pipes are present), filling in `argv`,
  redirection targets, and heredoc information.
- **Syntax Checker** — detects invalid pipe placement, invalid redirection
  syntax, and unclosed quotes before execution is attempted.
- **Expander** — replaces `$VAR` and `$?` with their values, respecting quote
  rules (no expansion inside single quotes).

### Execution (`srcs/executor`, `srcs/builtin`, `srcs/signals`, `srcs/utils`)

- **`executor.c` / `executor_utils.c`** — routes a parsed command to a single-
  command or pipeline execution path; runs the fork/execve/wait cycle for
  external commands; decides whether a builtin runs in the parent or in a
  forked child.
- **`path.c` / `path_utils.c`** — resolves a command name to an executable
  path, either by searching `PATH` (split on `:`, first match wins) or by
  using the path directly when it contains a `/`.
- **`pipe.c` / `pipe_child.c`** — implements multi-command pipelines: creates
  a pipe per adjacent pair of commands, forks one child per command, and
  connects each child's stdin/stdout to the correct pipe ends, closing every
  fd that isn't needed so that EOF propagates correctly.
- **`redirection.c`** — applies `<`, `>`, `>>` and heredoc redirections via
  `open`/`dup2` before a command runs.
- **`heredoc.c` / `heredoc_utils.c`** — reads heredoc input in a dedicated
  child process (so it can be cancelled with `Ctrl-C` without killing the
  shell) and feeds it to the command through a pipe.
- **`builtin/`** — implementations of `echo`, `cd`, `pwd`, `export`, `unset`,
  `env`, and `exit`, plus the environment-array helpers (`env_tools.c`) they
  share.
- **`signals/signals.c`** — installs the shell's `SIGINT`/`SIGQUIT` handlers
  for interactive mode, and the default handlers used inside child processes.
- **`utils/`** — shared helpers (string utilities, output helpers, cleanup on
  exit) used by both parsing and execution code.

---

## Resources

### References

- Linux manual pages: `fork(2)`, `execve(2)`, `pipe(2)`, `dup2(2)`,
  `waitpid(2)`, `open(2)`, `signal(7)`, `sigaction(2)`
- [Lexical analysis — Wikipedia](https://en.wikipedia.org/wiki/Lexical_analysis)
- The 42 `minishell` subject and evaluation sheet (provided by 42)

### AI Usage

AI assistance was used differently for each part of the project:

**Parsing part** — ChatGPT was used to help organize the explanation of the
lexer/parser/syntax/expansion design and to improve the clarity of technical
descriptions.

**Execution part** — Claude (Anthropic) was used as a tutor throughout the
implementation and debugging of the execution logic, specifically for:

- Building a step-by-step conceptual understanding of `fork`, `execve`,
  `wait`, `dup2`, and pipe mechanics (including hands-on experiments to
  observe process isolation, fd inheritance, and why file descriptors must be
  closed for `EOF` to propagate correctly in a pipeline).
- Cross-checking observed shell behavior (redirections, quoting, `$?`,
  `PATH` resolution, builtin option handling) against real `bash` output to
  confirm which differences were bugs versus expected/allowed deviations.
- Drafting this README.