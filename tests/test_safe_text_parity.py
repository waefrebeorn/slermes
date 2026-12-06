#!/usr/bin/env python3
"""_safe_text: C port vs live Python, including the whitespace classes the gate cannot carry.

Python:  text = "" if text is None else str(text); return text if text.strip() else _EMPTY_TEXT_PLACEHOLDER
Placeholder is "(empty)" -- the C used to print "[empty text]", which no caller could have matched.

Cases travel as HEX through a file, not argv: on Windows main() receives ANSI argv, and control characters and
multi-byte text do not survive that channel. The interesting cases here are exactly those -- \v, \f, a tab-only
body, and a two-byte character -- because the C's strip loop originally covered only space/tab/CR/LF and Python's
strip() also removes \v and \f.

Run: python tests/test_safe_text_parity.py
"""
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TB = os.path.join(REPO, ".testbin")
SRC = os.path.join(REPO, "src", "agent", "bedrock_adapter.c")
GCC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
_WINLIBS_ROOT = os.path.dirname(os.environ.get("WINLIBS", r"C:\winlibs\mingw64").rstrip("\\/"))
PY = sys.executable

CASES = ["hello", "", "   ", "\t", " x ", "a b", "x\ty", "  \t  ",
         "\x0b", "\x0c", "\x0b\x0c", "\n\r\t ", "\u00e9"]


def build() -> bool:
    os.makedirs(TB, exist_ok=True)
    drv = os.path.join(TB, "st_hex.c")
    open(drv, "w", newline="\n").write(
        '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n'
        'char *agent_bedrock_adapter_u_safe_text(const char*);\n'
        'static int hx(char c){return c<=\'9\'?c-\'0\':(c|32)-\'a\'+10;}\n'
        'int main(int c,char**v){FILE*f=fopen(v[1],"rb");char line[20000];\n'
        ' while(fgets(line,sizeof line,f)){size_t n=strlen(line);\n'
        '  while(n&&(line[n-1]==\'\\n\'||line[n-1]==\'\\r\'))line[--n]=0;\n'
        '  char buf[9000];size_t bn=0;\n'
        '  for(size_t i=0;i+1<n;i+=2) buf[bn++]=(char)((hx(line[i])<<4)|hx(line[i+1]));\n'
        '  buf[bn]=0;\n'
        '  char*r=agent_bedrock_adapter_u_safe_text(buf);\n'
        '  for(const unsigned char*q=(unsigned char*)r;*q;q++)printf("%02x",*q);\n'
        '  puts("");free(r);}\n return 0;}\n')
    inc = []
    for d in ("include/compat", "include", "lib", "src", "lib/libjson", "lib/libhash",
              "lib/libcrypto", "lib/libuuid", "lib/libplugin", "lib/libhive", "lib/hive"):
        inc += ["-I", os.path.join(REPO, *d.split("/"))]
    inc += ["-I", os.path.join(_WINLIBS_ROOT, "extra-inc"), "-I", os.path.join(_WINLIBS_ROOT, "extra-inc", "tre")]
    r = subprocess.run([GCC, "-std=c11", "-O1", "-D_GNU_SOURCE", "-include", "hermes_win32.h"] + inc +
                       ["-o", os.path.join(TB, "sth.exe"), drv, SRC,
                        os.path.join(REPO, "lib", "libjson", "json.o")], capture_output=True, text=True)
    if r.returncode != 0:
        print("BUILD FAIL:", r.stderr[-600:])
        return False
    return True


def main() -> int:
    if not build():
        return 2
    inf = os.path.join(TB, "st_hex.txt")
    open(inf, "w").write("\n".join(c.encode().hex() for c in CASES) + "\n")
    cj = os.path.join(TB, "st_cases.json")
    json.dump(CASES, open(cj, "w", encoding="utf-8"), ensure_ascii=False)

    code = ("import json,sys\n"
            "sys.path.insert(0, r'C:\\Users\\eman5\\hermes-agent')\n"
            "from agent.bedrock_adapter import _safe_text as f\n"
            "cases = json.load(open(sys.argv[1], encoding='utf-8'))\n"
            "print(json.dumps([f(s).encode().hex() for s in cases]))")
    exp = json.loads(subprocess.run([PY, "-c", code, cj], capture_output=True, text=True).stdout)
    got = subprocess.run([os.path.join(TB, "sth.exe"), inf], capture_output=True, text=True).stdout.splitlines()

    bad = [(c, e, g) for c, e, g in zip(CASES, exp, got) if e != g]
    for c, e, g in bad:
        print(f"  DIFF {c!r:12} C={bytes.fromhex(g)!r:16} PY={bytes.fromhex(e)!r}")
    print(f"{len(CASES)} cases: {len(CASES)-len(bad)} match")
    print("SAFE_TEXT PARITY:", "OK" if not bad else "MISMATCH")
    return 0 if not bad else 1


if __name__ == "__main__":
    raise SystemExit(main())
