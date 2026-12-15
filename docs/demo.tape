# From the repository root, run make and then vhs docs/demo.tape.
Output docs/demo.gif
Set Shell "bash"
Set FontSize 20
Set Width 1080
Set Height 480
Set Theme "Dracula"
Set Padding 24
Set TypingSpeed 45ms

Hide
Type "clear && env -i PATH=/usr/bin:/bin TERM=xterm-256color ./minishell" Enter
Sleep 600ms
Show

Type "export COLOR=blue" Enter
Sleep 350ms
Type 'echo "$COLOR" | tr a-z A-Z' Enter
Sleep 850ms
Type 'export COLOR=red | cat' Enter
Sleep 350ms
Type 'echo "parent: $COLOR"' Enter
Sleep 950ms
Type "cat << END" Enter
Sleep 250ms
Type "heredoc: $COLOR" Enter
Sleep 250ms
Type "END" Enter
Sleep 950ms
Type 'false | true ; echo "last stage: $?"' Enter
Sleep 800ms
Type 'true | false || echo "recovered from $?"' Enter
Sleep 1300ms
Hide
Type "exit" Enter
