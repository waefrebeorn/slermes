#!/usr/bin/env python3
"""Behavioural parity test: session_truncate vs LIVE Python session_recap._truncate.

Covers the three defects this port had, each of which only shows on input the old fixtures never used:

  1. NO SANITISATION. Python calls sanitize_display_text() first: it strips ANSI escapes, converts CR to
     LF (so a \\r-overwrite cannot hide content), and drops other control characters. A recap line is
     replayed to a terminal, so a stored message containing ESC sequences could clear the screen,
     retitle the window or restyle adjacent UI. The C passed all of it through.
  2. TRAILING SPACE. Python is " ".join(text.split()), which trims both ends; the old C loop left a
     trailing space whenever the input ended in whitespace.
  3. BYTE vs CHARACTER truncation. Python slices characters. The old C cut bytes, so non-ASCII text was
     truncated mid-codepoint and produced invalid UTF-8.

Usage: python tests/test_session_recap_truncate_parity.py
"""
from __future__ import annotations

import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

CASES = [
    ("hello world", 20),                  # shorter than limit: unchanged
    ("  hello   world  ", 20),            # leading/trailing/collapsed whitespace
    ("line1\nline2", 20),                 # newline collapses to a space
    ("tab\there", 20),
    ("abc   ", 3),                        # trailing space must be gone (defect 2)
    ("\x1b[31mred\x1b[0m text", 20),      # ANSI colour must be stripped (defect 1)
    ("\x1b]0;title\x07after", 20),        # OSC title-set must be stripped
    ("a\rb", 20),                         # CR becomes LF, then collapses
    ("abc\x07def", 20),                   # BEL is a control char: dropped
    ("hello\x00world", 20),               # NUL terminates in C; compared accordingly below
    ("abcdefghij", 5),                    # truncation: 4 chars + ellipsis
    ("abcdefghij", 1),                    # limit 1: just the ellipsis
    ("abcde fghij", 5),                   # rstrip before the ellipsis
    ("éééééé", 3),                        # multi-byte: characters, not bytes (defect 3)
    ("日本語テキスト", 3),
    ("mixé 日本 abc", 6),
    ("", 10),                             # empty input
    ("   ", 10),                          # whitespace only
    ("a" * 300, 300),                     # exactly at the limit
    ("a" * 301, 300),                     # one over
]

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void session_truncate(const char *text, int limit, char *out, size_t out_cap);
/* text arrives on STDIN as raw UTF-8 bytes: argv does not survive this host's code page, which made
 * every non-ASCII fixture look like a port failure when the port was fine. */
int main(int argc, char **argv) {
    if (argc < 2) return 2;
    static char in[16384];
    size_t n = fread(in, 1, sizeof(in) - 1, stdin);
    in[n] = '\0';
    static char buf[16384];
    session_truncate(in, atoi(argv[1]), buf, sizeof buf);
    fwrite(buf, 1, strlen(buf), stdout);
    return 0;
}
"""

PY_SCRIPT = r'''
import json, sys
sys.path.insert(0, sys.argv[1])
from hermes_cli.session_recap import _truncate
cases = json.load(sys.stdin)
print(json.dumps([_truncate(t, n) for t, n in cases]))
'''


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    src = os.path.join(bindir, "srtr_drv.c")
    exe = os.path.join(bindir, "srtr_drv.exe")
    with open(src, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    obj = os.path.join(REPO, "src", "hermes_cli", "session_recap.o")
    if not os.path.isfile(obj):
        print(f"missing {obj}; compile src/hermes_cli/session_recap.c first", file=sys.stderr)
        return 2
    cmd = [CC, src, obj, os.path.join(REPO, "lib", "libjson", "json.c"),
           "-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "lib", "libjson"), "-D_GNU_SOURCE", "-o", exe]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        print(r.stderr[-1500:], file=sys.stderr)
        return 2

    # NUL cannot cross the stdin boundary either (strlen ends the string), so that case is compared on its prefix.
    payload = [(t.split("\x00")[0], n) for t, n in CASES]
    py = subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(payload),
                        capture_output=True, text=True)
    if not py.stdout.strip():
        print("python side produced nothing:", py.stderr[-1200:], file=sys.stderr)
        return 2
    expected = json.loads(py.stdout)

    mismatches = 0
    for (text, limit), want in zip(payload, expected):
        got = subprocess.run([exe, str(limit)], input=text.encode("utf-8"),
                             capture_output=True).stdout.decode("utf-8", "replace")
        if got != want:
            mismatches += 1
            print(f"MISMATCH {text!r} limit={limit}\n  C ={got!r}\n  PY={want!r}")

    print(f"session_recap _truncate parity: {len(payload)} cases, {mismatches} mismatches")
    return 1 if mismatches else 0


if __name__ == "__main__":
    raise SystemExit(main())
