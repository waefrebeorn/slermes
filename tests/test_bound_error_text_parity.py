#!/usr/bin/env python3
"""_bound_error_text: C port vs live Python, including the UTF-8 boundary the gate cannot reach.

The gate feeds fixtures through argv, and on Windows main() receives ANSI argv: a multi-byte character arrives as
one 0x8x byte, which looks like a boundary bug in the port when it is a property of the channel. This test writes
the cases to a file and reads them as raw bytes, the same way the real caller supplies an error body.

What it pins:
  - the cap is 2048 CHARACTERS (_MAX_TOOL_ERROR_CHARS), not the 4000 the old C used;
  - the marker is the ellipsis "\u2026 [truncated]", not ASCII "...[TRUNCATED]";
  - truncation lands on a code-point boundary, so a 1500-character string of 'e-acute' (3000 bytes) survives
    intact and a 600-emoji string is cut at 2048 code points rather than mid-sequence.

Run: python tests/test_bound_error_text_parity.py
"""
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TB = os.path.join(REPO, ".testbin")
SRC = os.path.join(REPO, "src", "tools", "registry_error_text.c")
GCC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
PY = sys.executable

CASES = [
    "short text",
    "x" * 2048,
    "x" * 2049,
    "y" * 5000,
    "\u00e9" * 1500,                 # 1500 code points, 3000 bytes: must NOT be truncated
    "\u00e9" * 1024 + "z" * 1024,     # crosses the cap on a multi-byte boundary
    "\U0001f600" * 600,              # cut inside a run of 4-byte characters
    "a" * 2047 + "\u00e9",            # cap lands exactly on a multi-byte char
]


def build() -> bool:
    os.makedirs(TB, exist_ok=True)
    drv = os.path.join(TB, "bet_file.c")
    open(drv, "w", newline="\n").write(
        '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n'
        'char *registry_bound_error_text(const char*);\n'
        'int main(int c,char**v){FILE*f=fopen(v[1],"rb");char line[20000];\n'
        ' while(fgets(line,sizeof line,f)){size_t n=strlen(line);\n'
        '  while(n&&(line[n-1]==\'\\n\'||line[n-1]==\'\\r\'))line[--n]=0;\n'
        '  char*r=registry_bound_error_text(line);\n'
        '  for(const unsigned char*q=(unsigned char*)r;*q;q++)printf("%02x",*q);\n'
        '  puts("");free(r);}\n return 0;}\n')
    r = subprocess.run([GCC, "-std=c11", "-O1", "-o", os.path.join(TB, "betf.exe"), drv, SRC],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print("BUILD FAIL:", r.stderr[-600:])
        return False
    return True


def main() -> int:
    if not build():
        return 2
    inf = os.path.join(TB, "bet_cases.txt")
    with open(inf, "wb") as fh:
        fh.write(("\n".join(CASES) + "\n").encode("utf-8"))
    cj = os.path.join(TB, "bet_cases.json")
    json.dump(CASES, open(cj, "w", encoding="utf-8"), ensure_ascii=False)

    code = ("import json,sys\n"
            "sys.path.insert(0, r'C:\\Users\\eman5\\hermes-agent')\n"
            "from tools.registry import _bound_error_text as f\n"
            "cases = json.load(open(sys.argv[1], encoding='utf-8'))\n"
            "print(json.dumps([f(s).encode().hex() for s in cases]))")
    exp = json.loads(subprocess.run([PY, "-c", code, cj], capture_output=True, text=True).stdout)
    got = subprocess.run([os.path.join(TB, "betf.exe"), inf], capture_output=True, text=True).stdout.splitlines()

    bad = [(i, e, g) for i, (e, g) in enumerate(zip(exp, got)) if e != g]
    for i, e, g in bad:
        print(f"  DIFF case {i} (chars {len(CASES[i])}): PY {len(e)//2} bytes, C {len(g)//2} bytes")
    print(f"{len(CASES)} cases: {len(CASES)-len(bad)} match")
    print("BOUND_ERROR_TEXT PARITY:", "OK" if not bad else "MISMATCH")
    return 0 if not bad else 1


if __name__ == "__main__":
    raise SystemExit(main())
