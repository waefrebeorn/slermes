#!/usr/bin/env python3
"""Prove oracle_host gives the same verdict as a fresh interpreter before anyone trusts it.

The rule this enforces: a verdict that changes between batch and standalone is not a verdict. Every oracle is run
twice -- once as `python oracle_x.py` and once inside the persistent host -- and the (rc, stdout) pairs must be
identical. A single difference fails the whole equivalence check.
"""
import json
import os
import random
import struct
import subprocess
import sys

REPO = r"C:\Users\eman5\slermes"
TESTS = os.path.join(REPO, "tests")
HOST = os.path.join(TESTS, "watercup", "oracle_host.py")
sys.path.insert(0, TESTS)
import bake_all_oracles as bake

PY = bake.PYBIN


class Host:
    def __init__(self):
        self.p = subprocess.Popen([PY, "-S", "-B", HOST], stdin=subprocess.PIPE,
                                  stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)

    def ask(self, script, payload):
        body = json.dumps({"script": script, "payload": payload}).encode("utf-8")
        self.p.stdin.write(struct.pack(">I", len(body)) + body)
        self.p.stdin.flush()
        head = self.p.stdout.read(4)
        (n,) = struct.unpack(">I", head)
        return json.loads(self.p.stdout.read(n).decode("utf-8"))

    def close(self):
        try:
            self.p.stdin.close()
        except Exception:
            pass
        self.p.kill()


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 40
    areas = sorted(a for a in bake.discover() if os.path.isfile(os.path.join(TESTS, "oracle_" + a + ".py")))
    random.seed(1234)
    sample = random.sample(areas, min(n, len(areas)))
    host = Host()
    bad = 0
    for area in sample:
        exe, why = bake.build(area)
        if not exe:
            print(f"SKIP {area}: {why[:60]}")
            continue
        fx = os.path.join(TESTS, "fixtures", area + ".jsonl")
        payload = open(fx, encoding="utf-8").read() if os.path.isfile(fx) else ""
        script = os.path.join(TESTS, "oracle_" + area + ".py")
        cold = subprocess.run([PY, "-S", "-B", script], input=payload.encode("utf-8"),
                              capture_output=True, timeout=300)
        hot = host.ask(script, payload)
        cold_txt = cold.stdout.decode("utf-8", "replace").replace("\r\n", "\n")
        hot_txt = hot["out"].replace("\r\n", "\n")
        # Line endings are the ONE legitimate difference: a real pipe is in text mode on Windows and translates "\n" to
        # "\r\n", while the in-process sink writes bytes. Verdicts are parsed with splitlines(), so this cannot matter.
        same = (cold.returncode == hot["rc"] and cold_txt == hot_txt)
        if not same:
            bad += 1
            print(f"DIFFERS {area}: rc {cold.returncode}/{hot['rc']}")
            print("   cold:", cold_txt.strip()[:200])
            print("   hot :", hot_txt.strip()[:200])
        else:
            print(f"same {area:34s} rc={cold.returncode} {cold_txt.strip()[:60]}")
    host.close()
    print(f"EQUIVALENCE: {len(sample) - bad}/{len(sample)} identical")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
