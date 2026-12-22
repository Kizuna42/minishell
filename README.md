# minishell

[![CI](https://github.com/Kizuna42/minishell/actions/workflows/ci.yml/badge.svg)](https://github.com/Kizuna42/minishell/actions/workflows/ci.yml)

A shell written in C as a collaborative [42 Tokyo](https://42tokyo.jp/) project.
The lexer, recursive-descent parser and executor turn a line of text into a tree
of commands, then run it with `fork`, `execve`, `pipe`, `dup2` and `waitpid`.
GNU Readline handles terminal input.

**What happens when a builtin runs in a pipeline?** Try the three commands below.
The second `export` runs in a child process. The parent keeps its original value.

```console
minishell$ export COLOR=blue
minishell$ export COLOR=red | cat
minishell$ echo "$COLOR"
blue
```

![Terminal recording showing pipeline isolation, a here-document and recovery from a failed pipeline](docs/demo.gif)

[Design notes in Japanese · 設計と実装](docs/ARCHITECTURE.md) ·
[Behavior tests](test.sh) · [Interactive tests](tests/interactive.py)

## Build and run

Use a C compiler, Make and GNU Readline. On Debian or Ubuntu install
`build-essential libreadline-dev`. On macOS install the Xcode command line
tools and run `brew install readline`. The Makefile detects Homebrew's prefix.

```sh
make -j2
./minishell
```

Enter one command line at each prompt. Press Ctrl-C to discard the current
line. Use Ctrl-D at an empty prompt or type `exit` to leave.

## Try it

Type one line at a time and press Enter after each. The two `END` lines close the
here-documents.

```sh
export COLOR=blue
echo "$COLOR" | tr a-z A-Z
cat << END
value: $COLOR
END
cat << 'END'
value: $COLOR
END
false | true ; echo "last stage: $?"
true | false || echo "recovered from $?"
```

Expected output, with prompts omitted

```text
BLUE
value: blue
value: $COLOR
last stage: 0
recovered from 1
```

To replay the recording from the repository root, build the shell and run
`vhs docs/demo.tape` with [VHS](https://github.com/charmbracelet/vhs) installed.
This regenerates `docs/demo.gif` using a minimal environment.

## Follow a command through the code

For `echo blue | tr a-z A-Z > first > second`, the shell creates or truncates
both files. Only `second` receives `BLUE`. If opening `first` fails, the shell
leaves `second` untouched.

```mermaid
flowchart TD
    P["pipe"] --> L["echo blue"]
    P --> R["redirect to second"]
    R --> F["redirect to first"]
    F --> C["tr a-z A-Z"]
```

1. The [lexer](src/lexer/tokenizer.c) keeps quote information on each word.
   An unterminated quote rejects the entire line before any command runs.
2. The [parser](src/parser/parser_redirect_mixed.c) wraps the command in one
   node per redirection. The last operator becomes the outermost node.
3. The [pipeline executor](src/executor/pipes.c) connects the processes.
   The [redirection executor](src/executor/redirect_utils.c) then visits the
   nested redirects from the inside out, so files are opened left to right.
4. The [list executor](src/executor/executor_logical.c) makes the last stage's
   status available to `$?`, `&&` and `||` before evaluating the next command.

This follows the [POSIX redirection order](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/V3_chap02.html#tag_19_07)
and [Bash pipeline rules](https://www.gnu.org/software/bash/manual/html_node/Pipelines.html).

## Scope

- Builtins include `echo` with `-n`, `cd`, `pwd`, `export`, `unset`, `env` and `exit`.
- Commands support `PATH` lookup, pipes, `<`, `>`, `>>`, `<<`, single and double
  quotes, variable expansion, `$?`, `$$` and leading `~`.
- The shared code also handles `&&`, `||`, `;`, parenthesized groups and simple
  `*` patterns in the current directory. `make bonus` builds `./minishell_bonus`.
- This is a learning project with a subset of Bash syntax. Here-documents
  need a controlling terminal and are intended for short inputs. Unclosed
  quotes return status 2 immediately. Full field splitting, numbered file
  descriptors, command substitution, arithmetic and job control are outside
  the implemented subset. `a & b` runs sequentially.

## Verify

```sh
make test
make test-pty
make -j2 bonus
MINISHELL=./minishell_bonus bash test.sh
MINISHELL=./minishell_bonus python3 tests/interactive.py
norminette src includes libft
```

- `make test` checks stdout, including trailing newlines, and exit status
  across 91 cases. It runs each case in a fresh directory for each shell. Seven checks
  use fixed expectations, mostly for differences between Bash versions. It also
  checks that `ft_split` returns `NULL` cleanly when an allocation fails.
- `make test-pty` requires Python 3 on Unix. It drives the actual prompt
  through a pseudo-terminal and checks history, Ctrl-C, Ctrl-D, recovery
  from invalid input, quoting and multiple here-documents. For `cat << A << B`,
  the shell reads both bodies in order and passes only the second to `cat`.
- [CI](.github/workflows/ci.yml) checks Norminette, builds both targets and
  runs `make test` on Linux. The PTY suite is a separate local check.

The source headers and Git history retain the original contributors' credits.
Licensed under the [MIT License](LICENSE).
