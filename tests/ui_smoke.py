"""@file ui_smoke.py
@brief Smoke test interactif de l'interface ncurses via un pseudo-terminal

@details Lance le binaire dans un pty (fenêtre 100x30, TERM=xterm-256color,
HOME isolé), attend le premier écran, envoie la touche de lancement
automatique ('a' par défaut), vérifie que le résultat attendu s'affiche,
que Shift+Down (séquence ESC [1;2B, KEY_SF sous xterm) étend la sélection
(attribut vidéo inverse dans le flux brut), puis quitte proprement ('q',
code de sortie 0). Aucune dépendance externe.
"""

import os
import pty
import re
import select
import signal
import subprocess
import sys
import tempfile
import time

PROGRAM = (
    "Algorithme Smoke\n"
    "Variable x : entier\n"
    "Debut\n"
    "x <- 40\n"
    + "x <- x + 0\n" * 20
    + "x <- x + 2\n"
    "Afficher x\n"
    "Fin\n"
)
EXPECTED = b"42"
INITIAL_MARKER = b"40"


def strip_ansi(data):
    data = re.sub(rb"\x1b\[[0-9;?]*[A-Za-z]", b"", data)
    data = re.sub(rb"\x1b[()][0-9A-Ba-z]", b"", data)
    data = re.sub(rb"\x1b[=>]", b"", data)
    return data.replace(b"\r", b"")


def read_for(fd, proc, seconds):
    """Accumule la sortie du pty pendant au plus `seconds` secondes."""
    out = b""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            break
        ready, _, _ = select.select([fd], [], [], 0.2)
        if ready:
            try:
                chunk = os.read(fd, 65536)
            except OSError:
                break
            if not chunk:
                break
            out += chunk
    return out


def wait_for(fd, proc, needle, seconds):
    """Lit le pty jusqu'à voir `needle` (texte dépouillé) ou expiration."""
    seen = b""
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        seen += read_for(fd, proc, 1.0)
        if needle in strip_ansi(seen):
            return True, seen
        if proc.poll() is not None:
            break
    return needle in strip_ansi(seen), seen


def main():
    binary = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else "build/pasi")
    if not os.path.isfile(binary):
        print(f"FAIL: binaire introuvable: {binary}")
        return 1

    with tempfile.TemporaryDirectory() as tmp:
        prog = os.path.join(tmp, "smoke.txt")
        with open(prog, "w", encoding="utf-8") as fh:
            fh.write(PROGRAM)

        master, slave = pty.openpty()
        # Fenêtre 30 lignes x 100 colonnes (rows, cols)
        import fcntl
        import struct
        import termios

        fcntl.ioctl(
            slave, termios.TIOCSWINSZ, struct.pack("HHHH", 30, 100, 0, 0)
        )

        env = dict(os.environ)
        env["TERM"] = "xterm-256color"
        env["HOME"] = tmp

        proc = subprocess.Popen(
            [binary, prog],
            stdin=slave,
            stdout=slave,
            stderr=slave,
            start_new_session=True,
            close_fds=True,
            env=env,
        )
        os.close(slave)
        try:
            ok, _ = wait_for(master, proc, INITIAL_MARKER, 10)
            if not ok:
                print("FAIL: écran initial incomplet (source non affichée)")
                return 1

            os.write(master, b"a")  # lancement automatique
            ok, _ = wait_for(master, proc, EXPECTED, 20)
            if not ok:
                print("FAIL: résultat '42' jamais affiché après lancement")
                return 1

            # Shift+Down (KEY_SF sous xterm) : la sélection s'étend vers le
            # bas, la ligne sélectionnée est redessinée en vidéo inverse.
            read_for(master, proc, 1.0)  # drainer l'écran stable
            os.write(master, b"\x1b[1;2B")
            raw = read_for(master, proc, 3.0)
            if not re.search(rb"\[7m|;7m", raw):
                print("FAIL: Shift+Down n'a pas étendu la sélection (pas de vidéo inverse)")
                return 1

            os.write(master, b"q")  # quitter
            try:
                rc = proc.wait(timeout=5)
            except subprocess.TimeoutExpired:
                print("FAIL: l'interface ne quitte pas sur 'q'")
                return 1
            if rc != 0:
                print(f"FAIL: code de sortie {rc} après quitter proprement")
                return 1
        finally:
            if proc.poll() is None:
                proc.kill()
                try:
                    proc.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    os.killpg(proc.pid, signal.SIGKILL)
            os.close(master)

    print("UI smoke: OK (écran initial, exécution auto, résultat 42, sélection Shift+Down, sortie propre)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
