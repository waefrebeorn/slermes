#!/usr/bin/env python3
"""Parity: BOTH markdown-table renderers vs live Python realign_markdown_tables.

Two implementations of the same renderer ended up in the tree, which for several rounds was recorded as an
unresolved duplicate-symbol blocker:

  src/agent/markdown_tables.c       -> md_realign_markdown_tables   (declared in markdown_tables.h)
  src/agent/port_markdown_tables.c  -> port_md_realign_markdown_tables

`nm` settles the link question: markdown_tables.o defines only the former, port_markdown_tables.o only the
latter, so there is no multiple-definition and no silent winner. The blocker note was stale.

Keeping two renderers is still a risk -- either can rot while the other keeps the gates green -- so this test
measures each one against Python independently AND against each other. A future edit to one file shows up as
a diff here instead of as a table that renders slightly wrong in production.

Usage: python tests/test_markdown_realign_parity.py
"""
from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
OBJCOPY = os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "objcopy.exe")
PYBIN = os.path.join(os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"), ".venv", "Scripts", "python.exe")
WS = os.environ.get("HERMES_WS", (r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1" r"\environments\604f24761f31407bb4ee85fcd7acfe20\workspace"))

INCS = []
for _d in ("include/compat", "include", "lib", "lib/libdb", "lib/libskillusage", "src", "lib/libjson",
           "lib/libplugin", "lib/libhive", "lib/hive", "lib/libmcp"):
    INCS += ["-I", os.path.join(REPO, *_d.split("/"))]
INCS += ["-I", os.path.join(_WINLIBS_ROOT, "extra-inc")]
INCS += ["-include", "hermes_win32.h"]

T1 = "| a | bbbb |\n|---|---|\n| 11 | 2222 |\n"
T2 = "| key | value |\n|:--|--:|\n| x | y |\n| longer cell | z |\n"

CASES = [
    (T1, 80),
    (T1, -1),        # -1 == Python's None (unbounded)
    (T1, 12),        # narrow width forces a re-render decision
    (T2, 60),
    (T2, -1),
    ("not a table", 80),
    ("| a |\n|---|\n", 40),
]

PY_SCRIPT = r'''
import sys, json
sys.path.insert(0, sys.argv[1])
from agent.markdown_tables import realign_markdown_tables as f
out = []
for text, w in json.load(sys.stdin):
    try:
        out.append(f(text, w if w >= 0 else None))
    except TypeError:
        out.append(f(text))
print(json.dumps(out))
'''

DRIVER = r"""
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <io.h>
#include <fcntl.h>
char *md_realign_markdown_tables(const char *text, int available_width);
char *port_md_realign_markdown_tables(const char *text, int available_width);
void hermes_log(int level, const char *module, const char *fmt, ...) { (void)level; (void)module; (void)fmt; }
static char *slurp(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    char *b = (char *)malloc((size_t)n + 1); size_t q = fread(b, 1, (size_t)n, f); b[q] = 0;
    fclose(f); return b;
}
int main(int argc, char **argv) {
    if (argc < 4) return 2;
    _setmode(_fileno(stdout), _O_BINARY);
    char *in = slurp(argv[1]); if (!in) return 4;
    int w = atoi(argv[2]);
    char *out = strcmp(argv[3], "port") == 0 ? port_md_realign_markdown_tables(in, w)
                                             : md_realign_markdown_tables(in, w);
    if (!out) { fputs("\001NULL", stdout); return 0; }
    fwrite(out, 1, strlen(out), stdout);
    return 0;
}
"""


def main() -> int:
    bindir = os.path.join(REPO, ".testbin")
    os.makedirs(bindir, exist_ok=True)
    objs = []
    for src_name, dst, sym in (("markdown_tables.c", "md1.o", "md_realign_markdown_tables"),
                               ("port_markdown_tables.c", "md2.o", "port_md_realign_markdown_tables")):
        o = os.path.join(bindir, dst)
        # Recompile so this measures the CURRENT source, not a stale object.
        r = subprocess.run([CC] + INCS + ["-D_GNU_SOURCE", "-c",
                                          os.path.join(REPO, "src", "agent", src_name), "-o", o],
                           capture_output=True, text=True)
        if r.returncode != 0:
            print(f"compile failed for {src_name}:\n" + r.stderr[-900:], file=sys.stderr)
            return 2
        subprocess.run([OBJCOPY, f"--globalize-symbol={sym}", o], capture_output=True)
        objs.append(o)
    drv = os.path.join(bindir, "mdr_drv.c")
    exe = os.path.join(bindir, "mdr_drv.exe")
    stub = os.path.join(bindir, "mdr_stubs.c")
    with open(drv, "w", encoding="utf-8", newline="\n") as fh:
        fh.write(DRIVER)
    inc = ["-I", os.path.join(REPO, "include"), "-I", os.path.join(REPO, "lib"),
           "-I", os.path.join(REPO, "src", "agent")]
    stubs: list[str] = []
    while True:
        extra = [stub] if stubs else []
        res = subprocess.run([CC, drv] + objs + extra + inc + ["-D_GNU_SOURCE", "-o", exe],
                             capture_output=True, text=True)
        if res.returncode == 0:
            break
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        missing = [m for m in missing if m not in stubs and not m.startswith("regex_")]
        if not missing:
            print("cannot link:\n" + res.stderr[-1200:], file=sys.stderr)
            return 2
        stubs += missing
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))

    expect = json.loads(subprocess.run([PYBIN, "-c", PY_SCRIPT, WS], input=json.dumps(CASES),
                                       capture_output=True, text=True).stdout)
    casefile = os.path.join(bindir, "mdr_in.txt")
    md_bad = port_bad = disagree = 0
    for (text, w), want in zip(CASES, expect):
        with open(casefile, "w", encoding="utf-8", newline="") as fh:
            fh.write(text)
        a = subprocess.run([exe, casefile, str(w), "md"], capture_output=True).stdout.decode("utf-8", "replace")
        b = subprocess.run([exe, casefile, str(w), "port"], capture_output=True).stdout.decode("utf-8", "replace")
        if a != want:
            md_bad += 1
            print(f"md_realign MISMATCH w={w} {text.splitlines()[0][:24]!r}")
        if b != want:
            port_bad += 1
            print(f"port_realign MISMATCH w={w} {text.splitlines()[0][:24]!r}")
        if a != b:
            disagree += 1
            print(f"THE TWO RENDERERS DISAGREE w={w} {text.splitlines()[0][:24]!r}")

    n = len(CASES)
    print(f"markdown realign: md {n - md_bad}/{n}, port {n - port_bad}/{n} vs live Python; "
          f"renderer disagreements: {disagree}")
    return 1 if (md_bad or port_bad or disagree) else 0


if __name__ == "__main__":
    raise SystemExit(main())
