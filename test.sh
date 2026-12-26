#!/usr/bin/env bash
# ============================================================================
# minishell behavioural test suite
#
# 標準出力（末尾の改行を含む）と終了コードを Bash と比較する。
# Bash の世代で挙動が異なる一部のケースは期待値を明示する。
# 一致すれば PASS、違えば FAIL（差分を表示）。
#
#   make test            # ビルドして実行
#   MINISHELL=./minishell_bonus bash test.sh   # 任意のバイナリを対象に
#
# 注: heredoc(<<) は制御端末から本文を読む実装のため、パイプ入力での自動比較
#     には適さない。make test-pty で別途確認する
#     （詳細は docs/ARCHITECTURE.md §8）。
# ============================================================================

set -u

MINISHELL="${MINISHELL:-./minishell}"
REF_SHELL="${REF_SHELL:-bash}"

GREEN=$'\033[0;32m'; RED=$'\033[0;31m'; YEL=$'\033[0;33m'; RST=$'\033[0m'

pass=0; fail=0; total=0

# 絶対パス化（テスト中に cwd を移動するため）
case "$MINISHELL" in
    /*) : ;;
    *)  MINISHELL="$PWD/$MINISHELL" ;;
esac

if [ ! -x "$MINISHELL" ]; then
    printf '%sError:%s binary not found: %s  (run `make` first)\n' "$RED" "$RST" "$MINISHELL"
    exit 1
fi

WORKDIR="$(mktemp -d)" || exit 1
trap 'cd /; rm -rf "$WORKDIR"' EXIT
cd "$WORKDIR" || exit 1
export HOME="$WORKDIR" LC_ALL=C

# ケースとシェルごとに作業場所を分け、前の出力をグロブに混ぜない。
# 終了コードを追記し、コマンド置換で末尾の改行が消えるのを防ぐ。
run_case() {
    mkdir "$1-$total" && cd "$1-$total" || exit 1
    printf 'alpha\nbeta\ngamma\n' > infile.txt || exit 1
    : > one.txt && : > two.txt && : > note.log || exit 1
    printf '%s\n' "$input" | "$2" 2>/dev/null
    printf 'status=%d' "$?"
}

check() {
    name="$1"; input="$2"
    ms="$(run_case actual "$MINISHELL")" || exit 1
    if [ "$#" -eq 3 ]; then
        bs="$3"
    else
        bs="$(run_case expected "$REF_SHELL")" || exit 1
    fi
    total=$((total + 1))
    if [ "$ms" = "$bs" ]; then
        pass=$((pass + 1))
        printf '  %sPASS%s  %s\n' "$GREEN" "$RST" "$name"
    else
        fail=$((fail + 1))
        printf '  %sFAIL%s  %s\n' "$RED" "$RST" "$name"
        printf '        minishell: %s\n' "$(printf '%s' "$ms" | tr '\n' '|')"
        printf '        %-9s: %s\n' "$REF_SHELL" "$(printf '%s' "$bs" | tr '\n' '|')"
    fi
}

section() { printf '\n%s== %s ==%s\n' "$YEL" "$1" "$RST"; }

printf 'Target : %s\nRef    : %s\n' "$MINISHELL" "$REF_SHELL"

section "コマンド実行・echo"
check "echo simple"        'echo hello world'
check "echo -n"            'echo -n no trailing newline'
check "absolute path cmd"  '/bin/echo via abs path'
check "command not found"  'echo before
nosuchcmd_xyz
echo after'

section "パイプライン"
check "single pipe"        'echo one two three | wc -w'
check "multi pipe"         'echo abcde | cat | cat | wc -c'
check "pipe with grep"     'printf "x\ny\nz\n" | grep y'

check "last stage fails"    'true | false'
check "first stage fails"   'false | true'
check "pipeline builtin is isolated" 'export STAGE=outer
export STAGE=inner | cat
echo "$STAGE"'

section "リダイレクト"
check "redirect out"       'echo redirected > rd.out
cat rd.out'
check "append"             'echo a > app.out
echo b >> app.out
cat app.out'
check "redirect in"        'cat < infile.txt'
check "in + pipe"          'cat < infile.txt | wc -l'

check "last output wins" 'echo last > first.out > last.out
cat first.out
echo divider
cat last.out'
check "last input wins" 'cat < one.txt < infile.txt'
check "more than ten redirects" 'echo end >a >b >c >d >e >f >g >h >i >j >k >l
cat l'
check "failure stops later redirects" 'echo keep > safe.out
echo wrong < missing > safe.out
echo $?
cat safe.out'
check "early output is truncated" 'echo old > early.out
echo wrong > early.out < missing
echo $?
cat early.out'
check "quoted target" 'export FILE=wrong
echo literal > '\''$FILE'\''
cat '\''$FILE'\'''
check "variable target with spaces" 'export FILE="two words"
echo double > "$FILE"
cat "two words"'
check "globs resolved at execution" 'echo before > file.new ; echo after > *.new
cat file.new'
check "ambiguous redirect recovers" 'echo nope > *.txt || echo recovered'
check "redirect overrides pipeline" 'echo file > pipe.out | cat
cat pipe.out'

section "変数展開・クォート"
check "expand var"         'export NAME=world
echo hi $NAME'
check "exit status \$?"    'false
echo $?'
check "exit status ok"     'true
echo $?'
check "single quote"       'echo "$HOME stays" but '\''$HOME literal'\'
check "double quote"       'export V=42
echo "value is $V"'
check "empty var"          'echo "[$UNSET_VAR_XYZ]"'
check "pid in children" 'echo $$ > parent.pid
(echo $$) > subshell.pid
echo $$ | cat > pipe.pid
cmp parent.pid subshell.pid && cmp parent.pid pipe.pid && echo same'
check "dollar single quote" 'echo $'\''$HOME'\'' $'\''*'\'' $'\''~'\'''
check "dollar double quote" 'export V=42
echo $"*" $"$V"'

check "quoted empty and unquoted unset" 'unset UNSET_VAR_XYZ
printf "<%s>\n" "$UNSET_VAR_XYZ" $UNSET_VAR_XYZ end'
check "multiple statuses" 'false
echo "$?/$?/$?"'
check "unterminated double quote" 'echo before ; echo "open'
check "unterminated single quote" "echo prefix'open"
check "empty command" '""'
check "directory status" './'
check "missing command status" 'nosuchcmd_xyz'
check "non-executable status" './infile.txt'
check "cwd file is not a command" 'echo "echo wrong" > tool_xyz
chmod +x tool_xyz
tool_xyz
echo $?'
check "unset PATH runs cwd file" 'echo "echo ran" > tool_xyz
chmod +x tool_xyz
unset PATH
tool_xyz'
check "empty PATH runs cwd file" 'echo "echo ran" > tool_xyz
chmod +x tool_xyz
export PATH=
tool_xyz'

section "シバンのないスクリプト"
check "rest of input runs once" 'echo "echo in-script" > script
chmod +x script
./script
echo after'
check "redirect covers every line" 'echo "echo one" > script
echo "echo two" >> script
chmod +x script
./script > script.out
echo divider
cat script.out'

check "script has its own pid" 'echo '\''echo $$ > script.pid'\'' > script
echo '\''(echo $$) > nested.pid'\'' >> script
chmod +x script
echo $$ > shell.pid
./script
cmp script.pid nested.pid && echo same in script
cmp -s shell.pid script.pid || echo differs from shell'

section "ファイル記述子"
check "no extra fds in child" "sh -c 'for fd in 3 4 5 6 7 8; do (: <&\$fd) && echo open \$fd; done; echo done'"
check "no extra fds under redirect" "sh -c 'for fd in 3 4 5 6 7 8; do (: <&\$fd) && echo open \$fd; done; echo done' > fd.out
cat fd.out"

section "ビルトイン"
check "pwd after cd"        'cd /
pwd'
check "export+unset"       'export TMPV=set
unset TMPV
echo "[$TMPV]"'
check "export without value" 'export BARE_XYZ
export EMPTY_XYZ=
export | grep _XYZ'
# PWD の無い環境で起動した子の minishell を確かめるので、期待値を明示する。
check "cd - without PWD" 'echo "cd /usr" > cd.in
echo "cd -" >> cd.in
cd /
/usr/bin/env -u PWD "'"$MINISHELL"'" < "$OLDPWD/cd.in"' '/
status=0'
check "exit code value"    'exit 42'
check "exit inherits status" 'false
exit'
check "exit wraps" 'exit -1'
check "exit largest signed long" 'exit 9223372036854775807'
check "exit smallest signed long" 'exit -9223372036854775808'
check "exit overflow" 'exit 9223372036854775808' 'status=2'
check "exit underflow" 'exit -9223372036854775809' 'status=2'
check "exit whitespace" 'exit " 42 "'
check "exit only whitespace" 'exit "  "' 'status=2'
# Bash 5.3 で余分な引数のエラーコードが変わったため、シェルが続行することを確認。
check "exit too many arguments" 'exit 3 4
echo survived'
# Bash 3.2 は 255 を返す。Bash 5 に合わせる。
check "invalid exit" 'exit not_a_number' 'status=2'
# macOS の Bash 3.2 は余分な引数を無視するため、Bash 5 の期待値を明示する。
check "cd too many args"   'cd /
cd /tmp /
echo $?
pwd' '1
/
status=0'
check "export to child"    'export MS_TEST_VAR=visible
/usr/bin/env | grep ^MS_TEST_VAR='
check "unset from child"   'unset HOME
/usr/bin/env | grep -c ^HOME='

section "制御演算子 (bonus)"
check "and success"        'true && echo ok'
check "and fail"           'false && echo should_not_print'
check "or fail"            'false || echo recovered'
check "semicolon"          'echo first ; echo second'
check "\$? after ;"        'ls /nonexistent_xyz ; echo $?'
check "trailing ;"         'echo trailing ;'
check "and-or left assoc"  'false && echo no || echo yes'
check "or-and left assoc"  'true || echo no && echo yes'
check "mixed chain status" 'true && false || false ; echo $?'
check "subshell list"      '(echo a ; echo b) && echo c'
check "syntax: ; ;"        'echo a ; ; echo b'
check "syntax: | ;"        'echo a | ; echo b'
check "syntax: unclosed (" '(echo a'
check "syntax: stray )"    'echo a )'

check "syntax: command before (" 'echo before ; echo hi (oops)'
check "syntax: word after )" '(echo a) invalid'
check "syntax: word after ) redirect" '(echo a) > made.out b && echo next'
# Bash は標準入力の構文エラーで終了するため、続きの行の期待値を明示する。
check "rejected line has no effect" '(echo a) > made.out b
echo $?
cat made.out || echo absent' '2
absent
status=0'
check "redirects after )" '(echo a) > first.out > second.out && cat second.out'
check "syntax: incomplete pipe" '(echo a | )'
check "syntax: missing rhs" '(echo a && )'
check "syntax: missing lhs" '( | echo a)'

section "ワイルドカード (bonus)"
check "glob txt"           'echo *.txt'
check "glob log"           'echo *.log'
check "glob order" '/usr/bin/touch b a ab B _ 10 9 aa abc zz.txt a-b a.b 1 Z
printf "%s\n" * *.txt none* a*'

# --- heredoc は対話/専用確認（自動比較対象外） -------------------------------
section "heredoc (make test-pty)"
printf '  %sSKIP%s  heredoc は制御端末から読むため自動比較対象外（make test-pty で確認）\n' "$YEL" "$RST"

# --- サマリ -----------------------------------------------------------------
printf '\n%s--------------------------------------%s\n' "$YEL" "$RST"
printf 'Total: %d   %sPASS: %d%s   %sFAIL: %d%s\n' \
    "$total" "$GREEN" "$pass" "$RST" "$RED" "$fail" "$RST"

[ "$fail" -eq 0 ]
