#!/usr/bin/env python3
"""_looks_like_opaque_credential: C port (src/agent/redact_gaps.c) vs live Python.

The predicate decides whether a value under an ambiguous key like "token" is credential-shaped, so a false
negative leaks and a false positive corrupts prose ("CPU", "local"). Both directions are tested.

Raw BYTES through a file, not argv: on Windows main() receives ANSI argv, so the UTF-8 « of the
"«redacted:" prefix arrives as a single 0xAB byte and the prefix branch appears broken when it is not. That
mangled-argv reading was my first "defect" here -- the code was correct.

Covered: both prefix branches (*** and «redacted:), the 16-char all-hex rule at 15/16, the 20-char token
alphabet rule at 19/20, the len<12 early false, and the final >=2-character-class rule (lower/upper/digit)
including single-class 12-char strings that must be False. Also a CJK string, because Python's len() counts
code points while the C would be wrong if it counted bytes.

Run: python tests/test_opaque_credential_parity.py
"""
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TB = os.path.join(REPO, ".testbin")
OBJ = os.path.join(REPO, "src", "agent", "redact_gaps.o")
GCC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
PY = sys.executable
WS = os.environ.get("HERMES_WS", r"C:\Users\eman5\AppData\Local\hermes\installs\6f623c1c0ce6b8d1\environments\604f24761f31407bb4ee85fcd7acfe20\workspace")
CASES = [
    "***", "\u00abredacted:secret", "\u00abredacted:",            # both prefix branches
    "0123456789abcdef", "0123456789abcde",                          # hex rule: 16 vs 15
    "abcdefghij_/.+=ab", "abcdefghij_/.+=a",                        # token alphabet: 20 vs 19
    "", "abc123xyz", "local", "CPU",                                # len<12 -> False
    "Abcdefghijkl", "abcdefghijkl", "111111111111", "ABCDEFGHIJKL",  # >=2 classes required
    "Token_Value-9", "A1aaaaaaaaaa", "aaaaaaaaaaaa",
    "\u4f60\u597d\u4e16\u754c\u4f60\u597d\u4e16\u754c\u4f60\u597d\u4e16\u754c",  # 18 code points
    "sk-abcdefghijklmnop",
]


def build() -> bool:
    os.makedirs(TB, exist_ok=True)
    drv = os.path.join(TB, "oloc_file.c")
    open(drv, "w", newline="\n").write(
        '#include <stdio.h>\n#include <string.h>\n'
        'int looks_like_opaque_credential(const char*);\n'
        'int main(int argc,char**argv){\n'
        '  FILE*f=fopen(argv[1],"rb"); if(!f)return 2; char line[8192];\n'
        '  while(fgets(line,sizeof line,f)){\n'
        '    size_t n=strlen(line); while(n&&(line[n-1]==\'\\n\'||line[n-1]==\'\\r\')) line[--n]=0;\n'
        '    printf("%d\\n", looks_like_opaque_credential(line)?1:0);\n'
        '  } return 0; }\n')
    r = subprocess.run([GCC, "-std=c11", "-O1", "-o", os.path.join(TB, "olocf.exe"), drv, OBJ],
                       capture_output=True, text=True)
    if r.returncode != 0:
        print("BUILD FAIL:", r.stderr[-600:])
        return False
    return True


def main() -> int:
    if not build():
        return 2
    inf = os.path.join(TB, "oloc_cases.txt")
    with open(inf, "wb") as fh:
        fh.write(("\n".join(CASES) + "\n").encode("utf-8"))

    code = ("import json,sys\n"
            "sys.path.insert(0,sys.argv[1])\n"
            "import agent.redact as r\n"
            "print(json.dumps([1 if r._looks_like_opaque_credential(s) else 0 for s in json.loads(sys.argv[2])]))")
    res = subprocess.run([PY, "-c", code, WS, json.dumps(CASES)], capture_output=True, text=True)
    if not res.stdout.strip():
        print("PYTHON FAILED:", res.stderr[-400:])
        return 2
    exp = json.loads(res.stdout)
    got = subprocess.run([os.path.join(TB, "olocf.exe"), inf],
                         capture_output=True, text=True).stdout.split()

    bad = [(c, e, g) for c, e, g in zip(CASES, exp, got) if int(g) != e]
    for c, e, g in bad:
        print(f"  DIFF {c!r:28} C={g} PY={e}")
    print(f"{len(CASES)} cases: {len(CASES)-len(bad)} match, {len(bad)} differ")
    print("OPAQUE_CREDENTIAL PARITY:", "OK" if not bad else "MISMATCH")
    return 0 if not bad else 1


if __name__ == "__main__":
    raise SystemExit(main())
