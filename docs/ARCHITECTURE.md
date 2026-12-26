# Architecture / 設計ドキュメント

`minishell` は bash のサブセットを再実装した、ツリーウォーク型のコマンドインタプリタです。
入力一行を **字句解析 → 構文解析(AST) → 実行** の 3 段に分けて処理します。

```mermaid
flowchart LR
    A["入力行<br/>(readline)"] --> B[Lexer]
    B -->|トークン列| C[Parser]
    C -->|AST| E[Executor]
    E -->|実行する単語| D[Expander]
    D -->|引数とファイル名| E
    E -->|終了ステータス $?| A
```

この章では、各段の責務・データ構造・実行モデル・設計判断を説明します。

---

## 1. モジュール構成

```mermaid
flowchart TD
    main[main / main_utils<br/>REPL ループ・初期化] --> lexer
    main --> parser
    main --> executor
    subgraph lexer[lexer/ 字句解析]
        L1[lexer.c / tokenizer.c]
        L2[lexer_quote.c]
    end
    subgraph parser[parser/ 構文解析]
        P1[parser.c 再帰下降]
        P2[parser_redirect*.c]
        P3[parser_syntax*.c 構文検証]
    end
    subgraph executor[executor/ 実行]
        E1[executor.c ディスパッチ]
        E2[pipes.c / redirections.c]
        E3[heredoc_*.c]
        E4[builtin*.c]
    end
    subgraph utils[utils/ 共通基盤]
        U1[expand_*.c 変数展開・クォート]
        U2[env_*.c 環境変数]
        U3[wildcard*.c グロブ]
        U4[signal_*.c シグナル]
        U5[cleanup.c メモリ解放]
    end
    lexer --> parser --> executor
    executor --> utils
    parser --> utils
```

| レイヤ | ディレクトリ | 主な責務 |
| --- | --- | --- |
| REPL | `src/main.c`, `src/main_utils.c` | プロンプト表示・1行読み込み・全体ループ・FDバックアップ |
| Lexer | `src/lexer/` | 文字列をトークン列へ。クォート/演算子の識別 |
| Parser | `src/parser/` | トークン列から AST 構築・構文エラー検出 |
| Executor | `src/executor/` | AST を走査し fork/exec・パイプ・リダイレクト・ビルトインを実行 |
| Utils | `src/utils/` | 変数展開・クォート除去・環境変数・グロブ・シグナル・解放 |
| Bonus | `src/bonus/` | `*` グロブ拡張（制御演算子は `parser/parser_logical.c`・`executor/executor_logical.c`） |

---

## 2. データ構造（`includes/minishell.h`）

```c
typedef struct s_token {        // 字句解析の出力(連結リスト)
    t_token_type   type;        // WORD / PIPE / REDIRECT_* / AND / OR / ...
    char          *value;
    int            quote_type;  // QUOTE_NONE / SINGLE / DOUBLE
    struct s_token *next;
} t_token;

typedef struct s_ast_node {     // 構文解析の出力(二分木)
    t_node_type        type;    // COMMAND / PIPE / REDIRECT_* / AND / OR / SEMICOLON / BACKGROUND
    char             **args;    // COMMAND ノードの argv
    char              *filename;// REDIRECT ノードの対象ファイル / heredoc 区切り
    struct s_ast_node *left;
    struct s_ast_node *right;
} t_ast_node;

typedef struct s_minishell {    // シェル全体の状態
    t_env  *env_list;           // 環境変数(連結リスト)
    char  **envp;               // execve(2) 用配列（exec 直前に再構築）
    int     last_exit_status;   // $? の値
    int     stdin_backup;       // リダイレクト復元用
    int     stdout_backup;
    pid_t   pid;                // $$ の値（サブシェルとパイプでも起動時の PID。シバンのないスクリプトでは、それを実行する子の PID）
} t_minishell;
```

環境変数は「連結リスト (`t_env`)」と「`char **envp` 配列」の二重持ちになっている。
連結リストは `export`/`unset` と変数展開に使う。`execve(2)` の直前に `refresh_env_array()` が
連結リストから配列を作り直すため、外部コマンドにも `export`/`unset` の結果が反映される。

---

## 3. 文法と再帰下降パーサ

演算子の結合優先度を、関数呼び出しの入れ子で自然に表現している
（上ほど優先度が低い）。

```text
list      := and_or ((';' | '&') and_or)* ';'?   # 末尾の '&' は ')' の直前のみ許可
and_or    := pipeline (('&&' | '||') pipeline)*
pipeline  := command ('|' command)*
command   := (WORD | redirect)+ | '(' list ')' redirect*
redirect  := ('<' | '>' | '>>' | '<<') WORD
```

`&&` / `||` は同じ優先度の左結合（ループで左に畳み込む）で、`;` / `&` はそれより弱く結合する。
bash と同様に `false && echo no || echo yes` は `yes` を出力する。各左辺の実行後に `$?` を更新する。

| 文法規則 | 実装関数 | ファイル |
| --- | --- | --- |
| `list` / `and_or` | `parse_logical_ops()` | `parser/parser_logical.c` |
| `pipeline`  | `parse_pipeline()`     | `parser/parser_utils.c` |
| `command`   | `parse_command()`      | `parser/parser_command.c` |
| `redirect`  | `create_redirect_node()` | `parser/parser_redirect.c` |
| 構文検証     | `validate_syntax()`    | `parser/parser_syntax.c` |

閉じていない引用符は字句解析で検出し、行全体の実行を取りやめて終了コード 2 を返す。
その後の構文検証では、`|` の連続・行末の演算子・閉じない括弧・
リダイレクト先欠落などを検出して、副作用を出さずに早期エラーする。

### AST 例: `ls -la | grep .c > out.txt`

```mermaid
flowchart TD
    PIPE["NODE_PIPE"] --> L["NODE_COMMAND<br/>args = [ls, -la]"]
    PIPE --> R["NODE_REDIRECT_OUT<br/>filename = out.txt"]
    R --> RC["NODE_COMMAND<br/>args = [grep, .c]"]
```

`PIPE` ノードの左右をそれぞれ別プロセスで実行し、右側はコマンド実行前に
`out.txt` へ出力を張り替える。

---

## 4. 実行モデル

`execute_ast()` がノード種別でディスパッチする。

```mermaid
flowchart TD
    A[execute_ast] -->|NODE_PIPE| P[execute_pipeline]
    A -->|NODE_AND/OR/SEMICOLON/BACKGROUND| LG[execute_logical_ops]
    A -->|NODE_REDIRECT_*| RD[execute_redirections]
    A -->|NODE_COMMAND| C{builtin?}
    C -->|yes| BI[execute_builtin<br/>親プロセスで実行]
    C -->|no| EX[fork + execve<br/>子プロセスで実行]
```

- **外部コマンド**: `find_command_path()` が `PATH` を走査して実体を解決し、
  `fork()` → `execve()` → `waitpid()`。終了ステータスを `$?` に反映する。
- **ビルトイン**: パイプライン外の単独実行時は **親プロセス**で実行する。
  `cd`/`export`/`unset`/`exit` はシェル自身の状態を変える必要があるため、
  子プロセスでは効果が消えてしまうのがその理由。パイプラインの一段として使う場合は、
  他の段と同様に fork された子プロセスで実行する。
- **パイプライン**: `pipe(2)` で接続し、各辺を `fork` して `dup2(2)` で
  stdin/stdout を張り替える。親は両 FD を閉じてから両子を待つ。
  左右は同時に動くため、両方がエラーを出すときの表示の順は決まらない（bash も同じ）。
  右側に heredoc があるときは、左側が先頭の heredoc を読み終えるまで右側を待たせる
  （`heredoc_turn.c`）。待ち合わせには専用のパイプの EOF を使う。
- **リダイレクト**は、パイプを接続した後の標準入出力を `dup` で退避してから適用する。
  `echo ok > a > b` の構文木では `> b` が外側にある。`collect_redirections()` で
  ノード数に合わせた配列を作り、末尾からたどると入力順に `a`、`b` を開ける。
  ファイル名はその都度展開するため、同じ行で先に作ったファイルもグロブの対象になる。
  `cat < missing > b` のように最初の操作が失敗すれば、`b` に触れずに止める。
  成否にかかわらず `restore_fds()` で元の入出力を復元する。

### Heredoc の方針

`<<` は `pipe(2)` に本文を書き込み、その読み出し端を stdin に差し替える。
本文は **制御端末(tty) から逐次読み取る**実装で、対話 bash と同じ体感になる
（区切り行が来るまで読み続け、未クォートの区切りなら本文中の `$VAR` を展開する）。
複数の本文は登場順に読み、最後の heredoc の読み出し端を保持する。
その端を stdin に割り当てるのは、リダイレクトを入力順に処理して該当の `<<` に到達したとき。
`cat < file << END` は本文を、`cat << END < file` はファイルを読み取る。

---

## 5. 変数展開とクォート

実行するコマンドを選んでから、引数とリダイレクト先の単語を展開する。

```text
~ のチルダ展開  →  $VAR / $? / $$ の展開  →  グロブ  →  空の単語とクォート記号の除去
```

- シングルクォート内はリテラル（展開なし）。
- ダブルクォート内では変数を展開し、グロブを抑制する。
- `""` は空文字の引数を 1 個残す。未定義の変数を引用符なしで単独展開した場合、引数を残さない。
- `$?` と `$$` の数値文字列は展開時に確保する。次の走査位置を計算してから解放する。

---

## 6. シグナル設計

```c
extern volatile sig_atomic_t  g_signal_status;   // 唯一許可されるグローバル
```

- 対話時の `Ctrl+C` (SIGINT) は `g_signal_status` を更新し、Readline の行をリセットする。
  ハンドラ内で Readline の関数を呼んでいるため、非同期シグナル安全性には課題が残る。
- `Ctrl+\` (SIGQUIT) は対話時は無視。
- 子プロセス実行中は `setup_default_signal_handlers()` で既定動作に戻し、
  シグナルがそのまま子に届くようにする。
- 割り込まれた行の `$?` は 130 になる（bash 互換）。

グローバルを 1 個に限定しているのは 42 Norm の要件であると同時に、
シグナルハンドラから安全に触れる状態を最小化する設計上の意図でもある。

---

## 7. メモリ所有権

主なオブジェクトと解放関数の対応を示す。

| 生成物 | 解放関数 |
| --- | --- |
| トークン列 | `free_tokens()` |
| AST | `free_ast()`（再帰） |
| 環境変数リスト/配列 | `free_env()` / `free_args()` |
| シェル全体 | `cleanup_minishell()` |

1 行処理するごとにトークンと AST を生成・破棄する。リダイレクトの配列は
AST のノードを参照する。配列自体はコマンドを呼び出す前に解放する。

---

## 8. bash との既知の差分

- `heredoc` は制御端末から本文を読むため、スクリプトを丸ごと標準入力から
  パイプした場合（`printf '... << EOF ...' | minishell`）は本文を取り込めない。
  また本文を書き終えてから読み始めるので、パイプの容量を超える長文は停止するおそれがある。
- 複数行にまたがる引用符、完全な単語分割、バックスラッシュの全規則には未対応。
- ジョブ制御（`fg`/`bg`/`&` の完全なジョブ管理）は未対応。
- `&` はバックグラウンド実行せず、`a & b` は前景で順次実行する。入力末尾の `&`（例: `sleep 1 &`）は
  構文エラーとして拒否する（バックグラウンド実行は課題の必須要件外）。
- `2>/dev/null` のような FD 番号付きリダイレクトは未対応。
- 算術展開 `$(())`・コマンド置換 `$(...)` は対象外（課題スコープ外）。

---

## 参照

- ビルド/使い方: [../README.md](../README.md)
- 動作テストは `make test`、疑似端末での確認は `make test-pty` で実行できる。
- [POSIX Shell Command Language §2.7](https://pubs.opengroup.org/onlinepubs/9799919799/utilities/V3_chap02.html#tag_19_07)
- [GNU Bash Manual · Pipelines](https://www.gnu.org/software/bash/manual/html_node/Pipelines.html)
