#!/usr/bin/env python3
"""Bake EVERY flow-oracle fixture from its C harness, then grade the oracle against it.

THE HOLE THIS CLOSES. Measured 2026-11-28: 2,369 fixtures under tests/fixtures, of which 2,323 carry NO `out`
field, while 2,456 of the 2,515 `oracle_*.py` scripts compare against exactly that field. So the great majority of
the differential-oracle tier cannot pass -- it reports one mismatch per case before any code runs (measured:
oracle_agent_init_flow 179/179, oracle_model_metadata_flow 177/177). Every one of the 2,369 fixtures DOES have a
matching `tests/t_port_<name>.c` harness, which is what produces `out`.

tests/bake_flow_fixtures.py proved the join on two flows; this generalises it:

    discover fixtures ∩ harnesses
    build  harness + libjson (+ auto-stubs for genuinely foreign symbols)
    bake   run the harness over the fixture's {func,in} lines -> {func,in,out}
    grade  run the oracle over the baked bytes and report its exit code

USAGE
    python tests/bake_all_oracles.py --limit 12          # prove it on a batch, write nothing
    python tests/bake_all_oracles.py --only acp_modes    # one area
    python tests/bake_all_oracles.py --write --limit 50  # update fixtures in place
    python tests/bake_all_oracles.py --write             # the whole tier (long)

A harness that will not build is REPORTED, never skipped silently, and never counted as a pass.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = r"C:\winlibs\mingw64\bin\gcc.exe"
PYBIN = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"
TESTS = os.path.join(REPO, "tests")
FX = os.path.join(TESTS, "fixtures")
BIN = os.path.join(REPO, ".testbin", "bake_all")

# The repo's real build include set, copied from build/*.mk. A hand-assembled subset cost three separate
# debugging rounds (db/plugin/skill, then hive, then skillusage -> `fatal error: skill_usage.h`).
INCLUDES = ["-I", "include/compat", "-I", "include", "-I", "lib", "-I", "src", "-I", "src/cli", "-I", "src/cron", "-I", "src/gateway", "-I", "src/hermes_cli", "-I", "src/tools", "-I", "lib/libjson", "-I", "lib/libregex", "-I", "lib/libhash", "-I", "lib/libcrypto", "-I", "lib/libdb", "-I", "lib/libplugin", "-I", "lib/libskillusage", "-I", "lib/libmcp", "-I", "lib/libuuid", "-I", "lib/libhive", "-I", "lib/hive", "-I", "lib/libcron", "-I", "lib/libcredentialfiles", "-I", "lib/libcsv", "-I", "lib/libcurses_widget", "-I", "lib/libdifflib", "-I", "lib/libdotenv", "-I", "lib/libglob", "-I", "lib/libhttp", "-I", "lib/libomap", "-I", "lib/libpath", "-I", "lib/libproc", "-I", "lib/libtemplate", "-I", "lib/libtextwrap", "-I", "lib/libtui", "-I", "lib/libyaml", "-I", "lib/whisper_cpp/include", "-I", "C:/winlibs/extra-inc", "-I", "C:/winlibs/extra-inc/tre",
            "-D_GNU_SOURCE", "-include", "hermes_win32.h"]

# Engines and the port itself are never stubbed: a stub there deletes the behaviour being measured.
PROTECTED_PREFIXES = ("regex_", "json_", "mm_", "cc_", "antr_", "acv2_", "hc_", "w8_",
                      # NEVER stub crypto. Stubbing EVP_sha256 made every digest silently "" (a fingerprint and a
                      # session id became empty strings) while the harness still exited 0 -- measured here.
                      "EVP_", "HMAC", "OPENSSL_", "BN_", "RSA_", "EC_", "SHA256_", "MD5_", "BIO_", "X509_")


def discover() -> list[str]:
    fixtures = {f[:-6] for f in os.listdir(FX) if f.endswith(".jsonl")}
    harnesses = {f[7:-2] for f in os.listdir(TESTS) if f.startswith("t_port_") and f.endswith(".c")}
    return sorted(fixtures & harnesses)


_INDEX: dict[str, str] | None = None


def symbol_index() -> dict[str, str]:
    """symbol -> the prebuilt object that DEFINES it, over every .o under src/ and lib/.

    Why this exists: the first version of this baker auto-stubbed every undefined symbol, which silently DELETED the
    port from the measurement -- `acp_modes_*` was stubbed, json_string(NULL) followed, and the harness died with
    0xC0000005. That looked exactly like a C defect and was not one. A symbol the repo already ships an object for
    must be LINKED, never stubbed; only genuinely foreign symbols (http, path, platform probes) may be stubbed.
    """
    global _INDEX
    if _INDEX is not None:
        return _INDEX
    cache = os.path.join(BIN, "symindex.json")
    if os.path.isfile(cache):
        with open(cache, encoding="utf-8") as fh:
            _INDEX = json.load(fh)
        return _INDEX
    nm = r"C:\winlibs\mingw64\bin\nm.exe"
    objs: list[str] = []
    for root in ("src", "lib"):
        for dirpath, _dirs, files in os.walk(os.path.join(REPO, root)):
            objs += [os.path.join(dirpath, f) for f in files if f.endswith(".o")]
    idx: dict[str, str] = {}
    for i in range(0, len(objs), 250):
        res = subprocess.run([nm, "-g", "--defined-only"] + objs[i:i + 250], capture_output=True, text=True)
        cur = None
        for line in res.stdout.splitlines():
            if line.endswith(":") and ".o" in line:
                cur = line[:-1].strip()
                continue
            parts = line.split()
            if len(parts) >= 3 and parts[1] in ("T", "D", "B", "R", "G", "S", "W", "V"):
                idx.setdefault(parts[2], cur)
    os.makedirs(BIN, exist_ok=True)
    with open(cache, "w", encoding="utf-8") as fh:
        json.dump(idx, fh, separators=(",", ":"))
    _INDEX = idx
    return idx


def build(name: str) -> tuple[str | None, str]:
    """Compile the harness, LINKING every symbol a shipped object defines, stubbing only true foreigners."""
    exe = os.path.join(BIN, name + ".exe")
    stub = os.path.join(BIN, name + "_stubs.c")
    harness = os.path.join(TESTS, f"t_port_{name}.c")
    if not os.path.isfile(harness):
        return None, "no harness"
    idx = symbol_index()
    # Some harnesses `#include "<name>.c"` directly (inclusion compile). Find the source and add its directory,
    # otherwise the build dies with `fatal error: <name>.c: No such file or directory / compilation terminated`.
    # Parse the harness's own `#include "..."` lines and resolve EACH by basename under src/ and lib/, so the
    # source's directory is on the include path. Harnesses include names as varied as "<name>.c" and
    # "port_<name>.c"; guessing one pattern left 13 areas failing to compile.
    wanted: list[str] = []
    try:
        with open(harness, encoding="utf-8", errors="replace") as fh:
            for line in fh:
                m = re.match(r'\s*#\s*include\s+"([^"]+)"', line)
                if m and m.group(1).endswith((".c", ".h")):
                    b = os.path.basename(m.group(1))
                    if b not in wanted:
                        wanted.append(b)
    except OSError:
        pass
    extra_inc: list[str] = []
    if wanted:
        # A basename can exist in several dirs (gateway_gaps.c is in src/gateway AND src/hermes_cli). Order the
        # include dirs by where the harness's FIRST include is found, so the same name resolves the way the
        # harness's own module does; later dirs still cover includes that only exist elsewhere.
        first_pos: dict[str, int] = {}
        for root in ("src", "lib", "include"):
            for dirpath, _dirs, files in os.walk(os.path.join(REPO, root)):
                for pos, w in enumerate(wanted):
                    if w in files:
                        first_pos[dirpath] = min(first_pos.get(dirpath, 10**6), pos)
        def _affinity(d: str) -> int:
            parts = set(re.split(r"[_/\\]", name.lower()))
            return 0 if os.path.basename(d).lower() in parts else 1
        for d in sorted(first_pos, key=lambda k: (_affinity(k), first_pos[k], k)):
            extra_inc += ["-I", d]
    objs: list[str] = [harness, os.path.join(REPO, "lib", "libjson", "json.c")]
    stubs: list[str] = []
    for _ in range(200):
        extra = ([stub] if stubs else []) + objs[2:]
        cmd = [CC] + objs[:2] + extra + INCLUDES + extra_inc + ["-o", exe, "-lws2_32",
                                                          "-LC:/winlibs/extra-libs",
                                                          "-lpcre2-8", "-ltre", "-lz", "-lcrypto", "-lssl"]
        res = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
        if res.returncode == 0 and os.path.isfile(exe):
            return exe, ""
        cerr = [l for l in res.stderr.splitlines() if re.search(r"\.c:\d+:\d+: error:", l)]
        if cerr:
            return None, "compile: " + cerr[0].split("error:")[-1].strip()[:90]
        missing = sorted(set(re.findall(r"undefined reference to [`']([A-Za-z_][A-Za-z0-9_]*)'", res.stderr)))
        added = 0
        for m in missing:
            obj = idx.get(m)
            if obj and obj not in objs:
                objs.append(obj)
                added += 1
                if added >= 24:
                    break
        if added:
            continue
        stubable = [m for m in missing if m not in stubs
                    and m not in idx
                    and not any(m.startswith(p) for p in PROTECTED_PREFIXES)]
        if not stubable:
            first = (res.stderr.strip().splitlines() or ["?"])[-1]
            return None, "link: " + first[:60] + (" | missing=" + ",".join(missing[:4]) if missing else "")
        stubs += stubable
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))
    return None, "link rounds did not converge"


def main() -> int:
    args = sys.argv[1:]
    write = "--write" in args
    only = None
    limit = None
    offset = 0
    for i, a in enumerate(args):
        if a == "--only" and i + 1 < len(args):
            only = args[i + 1]
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--offset" and i + 1 < len(args):
            offset = int(args[i + 1])

    os.makedirs(BIN, exist_ok=True)
    names = discover()
    if only:
        names = [n for n in names if n == only or only in n]
    if offset:
        names = names[offset:]
    if limit:
        names = names[:limit]
    print(f"bake set: {len(names)} area(s)")

    baked = graded_ok = graded_bad = build_failed = 0
    failures: list[tuple[str, str]] = []
    for n in names:
        fixture = os.path.join(FX, n + ".jsonl")
        with open(fixture, "rb") as fh:
            cases = fh.read()
        exe, why = build(n)
        if not exe:
            build_failed += 1
            failures.append((n, why))
            continue
        out = subprocess.run([exe], input=cases, capture_output=True)
        if out.returncode != 0 or not out.stdout.strip():
            build_failed += 1
            failures.append((n, f"harness produced nothing (rc={out.returncode})"))
            continue
        if cases.count(b"\n") != out.stdout.count(b"\n"):
            build_failed += 1
            failures.append((n, "case count changed: %d -> %d"
                             % (cases.count(b"\n"), out.stdout.count(b"\n"))))
            continue
        baked += 1
        if write:
            with open(fixture, "wb") as fh:
                fh.write(out.stdout)
        oracle = os.path.join(TESTS, f"oracle_{n}.py")
        if not os.path.isfile(oracle):
            failures.append((n, "no oracle"))
            continue
        grade = subprocess.run([PYBIN, oracle], input=out.stdout, capture_output=True)
        tail = (grade.stdout.decode("utf-8", "replace").strip().splitlines() or ["<no output>"])[-1]
        if grade.returncode == 0:
            graded_ok += 1
            print(f"  OK    {n:44s} {tail[:70]}")
        else:
            graded_bad += 1
            failures.append((n, tail[:90]))

    print(f"\nbaked={baked} oracle_ok={graded_ok} oracle_fail={graded_bad} build_failed={build_failed}")
    if failures:
        print("did NOT reach a green oracle (reported, not skipped):")
        for n, why in failures[:40]:
            print(f"  {n:44s} {why}")
    return 0 if (graded_bad == 0 and build_failed == 0) else 1


if __name__ == "__main__":
    raise SystemExit(main())
