"""Exercise the real Readline prompt with a pseudo-terminal and synthetic inputs."""

import errno
import os
import select
import signal
import tempfile
import termios
import time

PROMPT = b"minishell$ "


def receive(fd, prompt=PROMPT):
    output = b""
    deadline = time.monotonic() + 5
    while prompt is None or not output.endswith(prompt):
        timeout = max(0, deadline - time.monotonic())
        if not select.select([fd], [], [], timeout)[0]:
            raise TimeoutError(f"waiting for {prompt!r}, got {output!r}")
        try:
            data = os.read(fd, 4096)
        except OSError as error:
            if error.errno != errno.EIO:
                raise
            data = b""  # Linux reports EIO when the slave closes.
        if not data:
            if prompt is not None:
                raise EOFError(output)
            return output
        output += data
    return output[:-len(prompt)].decode().replace("\r", "")


def session(fd):
    def command(line, expected):
        os.write(fd, line.encode() + b"\n")
        output = receive(fd).partition("\n")[2]  # Drop Readline's echo.
        if output != expected:
            raise AssertionError(f"{line!r}: expected {expected!r}, got {output!r}")
        print(f"PASS {line!r} -> {output!r}")

    receive(fd)
    command("echo first", "first\n")
    command("echo second", "second\n")
    command("\x1b[A\x1b[A", "first\n")
    command("echo abc | tr a-z A-Z > out", "")
    command("cat < out", "ABC\n")
    command("false | true ; echo $?", "0\n")
    command("true | false ; echo $?", "1\n")
    command("cat < missing || echo recovered", "minishell: missing: No such file or directory\nrecovered\n")
    command('echo nope ; echo "open', "minishell: syntax error near unexpected token `newline'\n")
    command('echo "recovered $?"', "recovered 2\n")
    os.write(fd, b"echo discarded")
    receive(fd, b"discarded")
    os.write(fd, b"\x03")
    receive(fd)
    # Readline temporarily enables terminal echo while delivering SIGINT.
    deadline = time.monotonic() + 5
    while termios.tcgetattr(fd)[3] & termios.ECHO:
        if time.monotonic() > deadline:
            raise TimeoutError("Readline did not resume after SIGINT")
        time.sleep(0.01)
    command("echo $?", "130\n")
    command("export COLOR=blue", "")
    for line, expected in [
        ("cat << END", "blue"),
        ("cat << 'END'", "$COLOR"),
        ("cat << END < out", "ABC"),
        ("cat < out << END", "blue"),
    ]:
        os.write(fd, line.encode() + b"\n")
        receive(fd, b"> ")
        os.write(fd, b"$COLOR\n")
        receive(fd, b"> ")
        command("END", expected + "\n")
        print(f"  {line}")
    # Read both bodies left-to-right. Only the final one feeds cat.
    for line in (b"cat << A << B", b"first", b"A", b"second"):
        os.write(fd, line + b"\n")
        receive(fd, b"> ")
    command("B", "second\n")
    # The stages take turns at the terminal, left first. The left stage's
    # prompt goes into the pipe, so only the right one is visible.
    for line in (b"true << A | tr a-z A-Z << B", b"left", b"A"):
        os.write(fd, line + b"\n")
        time.sleep(0.1)
    receive(fd, b"> ")
    os.write(fd, b"right\n")
    receive(fd, b"> ")
    command("B", "RIGHT\n")
    # Pasted at once, the left stage must read every body before the right
    # stage starts, wherever its here-documents are.
    for left, bodies in [
        ("(cat << A) > l", "a\nA\n"),
        ("(cat << A | tr a z) > l", "a\nA\n"),
        ("(cat << A ; cat << C)", "a\nA\nc\nC\n"),
        ("(cat << A && cat << C)", "a\nA\nc\nC\n"),
        ("(echo q ; cat << C)", "c\nC\n"),
        ("(/bin/echo q ; (cat << A) ; cat << C)", "a\nA\nc\nC\n"),
        ("(false && cat << C)", ""),
    ]:
        os.write(fd, f"{left} | cat << B > out\n{bodies}b\nB\n".encode())
        receive(fd)
        command("cat out", "b\n")
        print(f"  {left}")
    # A left stage blocked on a full pipe must not keep the right one waiting.
    os.write(fd, b"(yes ; true << C) | cat << B > out\nb\nB\nc\nC\n")
    receive(fd)
    command("cat out", "b\n")
    os.write(fd, b"\x04")
    receive(fd, None)


def main():
    binary = os.path.abspath(os.getenv("MINISHELL", "./minishell"))
    with tempfile.TemporaryDirectory() as work:
        pid, fd = os.forkpty()
        if pid == 0:
            try:
                os.chdir(work)
                env = {"HOME": work, "TERM": "dumb", "LC_ALL": "C", "PATH": "/usr/bin:/bin"}
                os.execve(binary, [binary], env)
            except OSError:
                os._exit(127)
        try:
            session(fd)
        except BaseException:
            os.kill(pid, signal.SIGKILL)
            raise
        finally:
            os.close(fd)
            _, status = os.waitpid(pid, 0)
        if status != 0:
            raise AssertionError(f"unexpected wait status: {status}")
        print("PASS Ctrl-D -> 0")


if __name__ == "__main__":
    main()
