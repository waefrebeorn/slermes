#!/usr/bin/env python3
"""_path_is_within: C port vs live Python's Path.relative_to, on this Windows host.

The function is a pure lexical predicate ("is path under root?"), so it is fully gate-able -- unlike the
argparse builders and exception walkers that make up most of the stub population.

Two comparisons, because the boolean alone hides the mechanism:
  1. PARTS: the C splitter must reproduce PureWindowsPath(s).parts exactly (hex-encoded so quoting cannot
     distort the comparison -- an earlier attempt compared repr() strings and reported 20/23 false diffs).
  2. BOOLEAN: 99 (path, root) pairs must equal relative_to's success/failure.

Windows specifics measured here, all of which broke earlier attempts:
  - "absolute" is not "starts with a separator": Path("/") has parts ("\\",) and is_absolute() is False;
  - "C:" is drive-RELATIVE while "C:/" is absolute;
  - "\\a\\b" fuses host+share into one root component ("\\a\\");
  - components compare case-insensitively but keep their case in parts ("C:" stays "C:");
  - ".." is never collapsed, so "/a/../b" IS within "/a" -- lexical containment, not path resolution.

Run: python tests/test_path_is_within_parity.py
"""
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TB = os.path.join(REPO, ".testbin")
SRC = os.path.join(REPO, "src", "gateway", "path_within.c")
GCC = os.environ.get("CC") or os.path.join(os.environ.get("WINLIBS", r"C:\winlibs\mingw64"), "bin", "gcc.exe")
PY = sys.executable

PARTS = ["/a/b", "/a", "a/b", "/a/../b", "/a/./b", "", "/a//b", "C:/x/y", "\\\\a\\\\b", "C:",
         "C:/", "C:foo", "\\", "\\\\host\\share\\x", "..", "/A/B"]
PATHS = ["/a/b", "/a/bc", "/a", "/a/b/c", "/A/B", "/a/../b", "C:/x/y", "C:/x", "a/b", "..", "."]
ROOTS = ["/a", "/a/b", "/", "/A", "C:/x", "C:/", "a", "", "/a/.."]


def build():
    os.makedirs(TB, exist_ok=True)
    hexdrv = os.path.join(TB, "pw_hex.c")
    open(hexdrv, "w", newline="\n").write(
        '#include <stdio.h>\nextern int wp_dump_hex(const char*,char*,int);\n'
        'int main(int c,char**v){for(int i=1;i<c;i++){char b[4096];wp_dump_hex(v[i],b,sizeof b);printf("%s\\n",b);}return 0;}\n')
    booldrv = os.path.join(TB, "pw_b.c")
    open(booldrv, "w", newline="\n").write(
        '#include <stdio.h>\n#include <stdbool.h>\nbool path_is_within(const char*,const char*);\n'
        'int main(int c,char**v){for(int i=1;i+1<c;i+=2)printf(path_is_within(v[i],v[i+1])?"1\\n":"0\\n");return 0;}\n')
    for drv, exe in ((hexdrv, "pwh.exe"), (booldrv, "pwb.exe")):
        r = subprocess.run([GCC, "-std=c11", "-O1", "-o", os.path.join(TB, exe), drv, SRC],
                           capture_output=True, text=True)
        if r.returncode != 0:
            print("BUILD FAIL:", r.stderr[-600:])
            sys.exit(2)


def py_parts(cases):
    code = ("import json,sys\nfrom pathlib import Path\n"
            "print(json.dumps(['/'.join(x.encode().hex() for x in Path(s).parts) for s in json.loads(sys.argv[1])]))")
    return json.loads(subprocess.run([PY, "-c", code, json.dumps(cases)],
                                     capture_output=True, text=True).stdout)


def py_bool(cases):
    code = ("import json,sys\nfrom pathlib import Path\ncs=json.loads(sys.argv[1]);o=[]\n"
            "for p,q in cs:\n  try: Path(p).relative_to(Path(q)); o.append(1)\n"
            "  except ValueError: o.append(0)\nprint(json.dumps(o))")
    return json.loads(subprocess.run([PY, "-c", code, json.dumps(cases)],
                                     capture_output=True, text=True).stdout)


def main():
    build()
    exp_parts = py_parts(PARTS)
    got_parts = subprocess.run([os.path.join(TB, "pwh.exe")] + PARTS,
                               capture_output=True, text=True).stdout.strip().splitlines()
    pbad = [(s, e, g) for s, e, g in zip(PARTS, exp_parts, got_parts) if e != g]
    for s, e, g in pbad:
        print(f"  PARTDIFF {s!r:20} C={g} PY={e}")

    pairs = [(p, q) for p in PATHS for q in ROOTS]
    args = [x for pair in pairs for x in pair]
    got_b = subprocess.run([os.path.join(TB, "pwb.exe")] + args,
                           capture_output=True, text=True).stdout.split()
    exp_b = py_bool(pairs)
    bbad = [(c, e, g) for c, e, g in zip(pairs, exp_b, got_b) if int(g) != e]
    for c, e, g in bbad:
        print(f"  BOOLDIFF {c} C={g} PY={e}")

    print(f"parts: {len(PARTS)-len(pbad)}/{len(PARTS)} identical")
    print(f"boolean: {len(pairs)-len(bbad)}/{len(pairs)} match")
    ok = not pbad and not bbad
    print("PATH_IS_WITHIN PARITY:", "OK" if ok else "MISMATCH")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
