#!/usr/bin/env python3
"""sweep_echo_fakes.py -- find "ports" whose whole body echoes its argument.

A function that carries a PoP comment but whose behaviour is `printf("%s\\n", arg)`
or a decode of a tab-separated "protocol" is not a port. It compiles, it links,
it moves the PORTED count, and it can never disagree with itself -- which is why
a green gate on one of them means nothing.

It also catches the family that reads `strchr(arg, '\t')`: the caller contract
those functions imagine (a tab-joined string encoding the arguments) exists
nowhere in the Python, so nothing can call them with the values they want.

Usage:
    python tests/watercup/sweep_echo_fakes.py            # census + JSON
    python tests/watercup/sweep_echo_fakes.py --top 20   # worst files first

Writes tests/watercup/build/echo_fakes.json: one row per suspect function with
file, line, C name, PoP target module and function.
"""
import argparse
import json
import os
import re
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src")
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "build", "echo_fakes.json")

POP = re.compile(r"/\*\s*PoP:\s*(\w+)\s*@\s*([\w/\.]+):([\w_]+)\s*\*/(.*?)(?=\n/\* PoP:|\Z)", re.S)
ECHO = re.compile(r'printf\(\s*"%s\\n"\s*,\s*arg\s*\)')
TAB = re.compile(r"strchr\(\s*arg\s*,\s*'\\\\t'\s*\)")


def scan(text):
    for m in POP.finditer(text):
        body = m.group(4)
        if ECHO.search(body) or (TAB.search(body) and body.count("printf") <= 6 and len(body) < 1600):
            yield {
                "line": text[: m.start()].count("\n") + 1,
                "c_fn": m.group(1),
                "py_module": m.group(2),
                "py_fn": m.group(3),
                "echo": bool(ECHO.search(body)),
            }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--top", type=int, default=10)
    args = ap.parse_args()

    rows = []
    for dp, _, fns in os.walk(SRC):
        for fn in sorted(fns):
            if not fn.endswith(".c"):
                continue
            path = os.path.join(dp, fn)
            with open(path, encoding="utf-8", errors="replace") as fh:
                text = fh.read()
            for row in scan(text):
                row["file"] = os.path.relpath(path, os.path.dirname(SRC)).replace("\\", "/")
                rows.append(row)

    rows.sort(key=lambda r: (r["file"], r["line"]))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(rows, fh, indent=1)
        fh.write("\n")

    per_file = {}
    for r in rows:
        per_file[r["file"]] = per_file.get(r["file"], 0) + 1
    echo = sum(1 for r in rows if r["echo"])
    print("echo/tab-protocol fakes: %d (pure echo: %d, tab-protocol: %d)"
          % (len(rows), echo, len(rows) - echo))
    print("files affected: %d" % len(per_file))
    for f, n in sorted(per_file.items(), key=lambda kv: -kv[1])[: args.top]:
        print("  %4d  %s" % (n, f))
    print("written: %s" % os.path.relpath(OUT, os.path.dirname(SRC)).replace("\\", "/"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
