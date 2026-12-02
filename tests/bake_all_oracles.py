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

import glob
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from contextlib import suppress

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bake_lock import bake_lock  # noqa: E402
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "watercup"))
import oracle_client  # noqa: E402  (one baker at a time; see tests/bake_lock.py)

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_CC = r"C:\winlibs\mingw64\bin\gcc.exe"
_CCACHE = r"C:\msys64\mingw64\bin\ccache.exe"
# ccache in front of the compiler. Every gate compiles its harness AND the whole of lib/libjson/json.c (139 KB) at
# -O3 from scratch, and those inputs are byte-identical across areas: compilation was measured at 93.7% of total gate
# time (median 9.81 s/area) with oracle 4.4% and run 2.0%. ccache's own published numbers put a direct-mode hit at
# ~145x cheaper than compiling, so this is the single largest lever the measurements point at. The product Makefile
# already builds through ccache; only the gate baker did not.
CC = [_CCACHE, _CC] if os.path.exists(_CCACHE) else [_CC]
PYBIN = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"
TESTS = os.path.join(REPO, "tests")
FX = os.path.join(TESTS, "fixtures")
BIN = os.path.join(REPO, ".testbin", "bake_all")

# The repo's real build include set, copied from build/*.mk. A hand-assembled subset cost three separate
# debugging rounds (db/plugin/skill, then hive, then skillusage -> `fatal error: skill_usage.h`).
INCLUDES = ["-I", "include/compat", "-I", "include", "-I", "lib", "-I", "src", "-I", "src/cli", "-I", "src/cron", "-I", "src/gateway", "-I", "src/hermes_cli", "-I", "src/tools", "-I", "lib/libjson", "-I", "lib/libregex", "-I", "lib/libhash", "-I", "lib/libcrypto", "-I", "lib/libdb", "-I", "lib/libplugin", "-I", "lib/libskillusage", "-I", "lib/libmcp", "-I", "lib/libuuid", "-I", "lib/libhive", "-I", "lib/hive", "-I", "lib/libcron", "-I", "lib/libcredentialfiles", "-I", "lib/libcsv", "-I", "lib/libcurses_widget", "-I", "lib/libdifflib", "-I", "lib/libdotenv", "-I", "lib/libglob", "-I", "lib/libhttp", "-I", "lib/libomap", "-I", "lib/libpath", "-I", "lib/libproc", "-I", "lib/libtemplate", "-I", "lib/libtextwrap", "-I", "lib/libtui", "-I", "lib/libyaml", "-I", "lib/whisper_cpp/include", "-I", "C:/winlibs/extra-inc", "-I", "C:/winlibs/extra-inc/tre",
            "-D_GNU_SOURCE", "-include", "hermes_win32.h"]

# The list above was hand-assembled from build/*.mk and kept missing directories -- lib/libtooloutput among them. Any
# harness that inclusion-compiles a source needing tool_output.h then died with "compilation terminated", which the
# ledger reports as a DEVICE failure, not a port defect, so the area silently never measured. Append every directory
# under include/, src/ and lib/ that actually contains a header; existing entries keep precedence because they come first.
def _header_dirs():
    out = []
    for _root in ("include", "src", "lib"):
        for _dp, _dn, _fn in os.walk(os.path.join(REPO, _root)):
            _dn[:] = [d for d in _dn if d not in ("tests", "build", "node_modules", ".git", ".ccache")]
            if any(f.endswith(".h") for f in _fn):
                out.append(os.path.relpath(_dp, REPO).replace(os.sep, "/"))
    return out


for _d in _header_dirs():
    if _d not in INCLUDES:
        INCLUDES += ["-I", _d]

# Engines and the port itself are never stubbed: a stub there deletes the behaviour being measured.
# "sm_" is here because it happened: service_manager's own asset was STUBBED (the cached stubs file read
# `void *sm_validate_profile_name(void) { return 0; }`), so the harness called a function that returned 0 and never
# wrote `err`, and every case printed stack garbage. A gate must never stub its own subject.
PROTECTED_PREFIXES = ("sm_", "regex_", "json_", "mm_", "cc_", "antr_", "acv2_", "hc_", "w8_",
                      # cpmc_ happened too: the first credential_pool_model_cooldowns bake stubbed
                      # cpmc_first_429_rotates and its four helpers (the gate's own subject) because the
                      # symbol index was one build behind, and every case then "measured" `return 0`.
                      "cpmc_",
                      # NEVER stub crypto. Stubbing EVP_sha256 made every digest silently "" (a fingerprint and a
                      # session id became empty strings) while the harness still exited 0 -- measured here.
                      "EVP_", "HMAC", "OPENSSL_", "BN_", "RSA_", "EC_", "SHA256_", "MD5_", "BIO_", "X509_")


def discover() -> list[str]:
    fixtures = {f[:-6] for f in os.listdir(FX) if f.endswith(".jsonl")}
    harnesses = {f[7:-2] for f in os.listdir(TESTS) if f.startswith("t_port_") and f.endswith(".c")}
    return sorted(fixtures & harnesses)


_INDEX: dict[str, str] | None = None
_DUP: dict[str, list[str]] = {}


def symbol_index() -> dict[str, str]:
    """symbol -> the prebuilt object that DEFINES it, over every .o under src/ and lib/.

    Why this exists: the first version of this baker auto-stubbed every undefined symbol, which silently DELETED the
    port from the measurement -- `acp_modes_*` was stubbed, json_string(NULL) followed, and the harness died with
    0xC0000005. That looked exactly like a C defect and was not one. A symbol the repo already ships an object for
    must be LINKED, never stubbed; only genuinely foreign symbols (http, path, platform probes) may be stubbed.
    """
    global _INDEX, _DUP
    if _INDEX is not None:
        return _INDEX
    # v2: the index now also records symbols defined by MORE THAN ONE object, because `setdefault` gave an arbitrary
    # winner (walk order). ac3_native_fallback was decided by which of auxiliary_client_flow3.o / auxiliary_client_gaps.o
    # happened to be met first: measured MEASURED_MATCH on one run and MEASURED_DIVERGENT on the next, with no source
    # change in between. The index is per-build, and the full rebuild moved every symbol anyway, so the name carries v2.
    cache = os.path.join(BIN, "symindex2.json")
    # The cache must expire when the OBJECTS change. It kept pointing smc_tool_category at the object that USED to
    # define it after the symbol was renamed away, so the gate linked a symbol-less object and reported
    # "missing=..." -- three rebuilds looked broken before the cache was suspected. Cheap guard: if any .o is newer
    # than the cache, rebuild it.
    if os.path.isfile(cache):
        try:
            cache_mtime = os.path.getmtime(cache)
            newest = 0.0
            for root, _dirs, files in os.walk(os.path.join(REPO, "src")):
                for f in files:
                    if f.endswith(".o"):
                        newest = max(newest, os.path.getmtime(os.path.join(root, f)))
            if newest > cache_mtime:
                os.remove(cache)
        except OSError:
            pass
    if os.path.isfile(cache):
        with open(cache, encoding="utf-8") as fh:
            d = json.load(fh)
        _INDEX = d["idx"]
        _DUP = d.get("dup", {})
        return _INDEX
    nm = r"C:\winlibs\mingw64\bin\nm.exe"
    objs: list[str] = []
    for root in ("src", "lib"):
        for dirpath, _dirs, files in os.walk(os.path.join(REPO, root)):
            objs += [os.path.join(dirpath, f) for f in files if f.endswith(".o")]
    idx: dict[str, str] = {}
    dup: dict[str, list[str]] = {}
    for i in range(0, len(objs), 250):
        res = subprocess.run([nm, "-g", "--defined-only"] + objs[i:i + 250], capture_output=True, text=True)
        cur = None
        for line in res.stdout.splitlines():
            if line.endswith(":") and ".o" in line:
                cur = line[:-1].strip()
                continue
            parts = line.split()
            if len(parts) >= 3 and parts[1] in ("T", "D", "B", "R", "G", "S", "W", "V"):
                # Only GLOBAL definitions can satisfy a link. nm's type column is lowercase for local/static
                # symbols: tui_slash_cmds.o has `t cmd_help` (a static twin), and indexing it made the baker link
                # that object instead of hermes_cli/cli_cmd_help.o, whose SDL closure then ran the 200-round loop
                # dry -- w31_anthropicm_b31360_p1/p2 reported BUILD_FAIL "missing=cmd_help,..." with the symbol
                # defined all along.
                if not parts[1].isupper():
                    continue
                sym = parts[2]
                if sym in idx:
                    if idx[sym] != cur:
                        dup.setdefault(sym, [idx[sym]]).append(cur)
                else:
                    idx[sym] = cur
    os.makedirs(BIN, exist_ok=True)
    with open(cache, "w", encoding="utf-8") as fh:
        json.dump({"idx": idx, "dup": dup}, fh, separators=(",", ":"))
    _INDEX = idx
    _DUP = dup
    return idx



# ---- gate build cost: two structural fixes, both measured ------------------------------------------------
# 1. json.c was recompiled on EVERY link round. Each gate links (`.c` + `-o exe`), which is a LINK invocation, so
#    ccache passes it straight through and caches nothing -- putting ccache in front changes nothing (measured: 13.57 s
#    cold vs 13.58 s warm on the same area). libjson never changes between areas, so compile it once.
# 2. The link loop resolves undefined symbols by trial: up to 200 rounds, each adding <=24 objects and RELINKING the
#    whole binary. A warm area needs the same object list every time, so remember it and converge in one round.
_JSON_OBJ = os.path.join(BIN, "_gate_json.o")
POISON = False   # set by poison_sweep.py (or --poison) to bake gates against a poisoning libjson
_OBJCACHE = os.path.join(BIN, "_objcache")


_GATE_OBJ_SWEPT = False


def _sweep_stale_gate_objs() -> None:
    """Delete other processes' gate-json objects once per process.

    Per-process objects remove the race, but a wave of 8 workers leaves 8 files and they would accumulate forever
    (this tree has already been 667 MB of .testbin once). Anything older than a few hours cannot belong to a live
    worker.
    """
    global _GATE_OBJ_SWEPT
    if _GATE_OBJ_SWEPT:
        return
    _GATE_OBJ_SWEPT = True
    cutoff = time.time() - 6 * 3600
    for path in glob.glob(os.path.join(BIN, "_gate_json*.o")):
        if os.path.getmtime(path) > cutoff:
            continue
        try:
            os.remove(path)
        except OSError:
            pass


def _gate_json_obj(inc: list[str]) -> str:
    """Path to a compiled libjson for the gate link, UNIQUE TO THIS PROCESS.

    POISON builds the same source with -DJSON_POISON_FREE, which fills a json node's own string buffers with 0xA5
    before freeing them. A gate that borrows a pointer into a node and reads it after the node is gone reads poison
    on EVERY run instead of whatever the allocator happened to leave, so the defect stops being a 1-in-10 coin flip.

    One object per process, never a shared one. The shared path was a real bug twice: first the compile wrote in place
    and a worker could link a half-written object (file_operations_flow 1/185 red, six clean re-runs); then the
    per-pid-temp + os.replace fix still failed, because on Windows os.replace raises PermissionError when another
    worker has the DESTINATION open for linking -- wave 16 died outright with WinError 32. Giving each process its own
    filename removes the shared resource instead of synchronising access to it.
    """
    _sweep_stale_gate_objs()
    src = os.path.join(REPO, "lib", "libjson", "json.c")
    base = _JSON_OBJ.replace(".o", "_poison") if POISON else _JSON_OBJ
    obj = f"{base}.{os.getpid()}.o"
    try:
        if os.path.isfile(obj) and os.path.getmtime(obj) >= os.path.getmtime(src):
            return obj
    except OSError:
        pass
    extra = ["-DJSON_POISON_FREE"] if POISON else []
    r = subprocess.run(list(CC) + ["-c", src, "-o", obj] + extra + inc, cwd=REPO,
                       capture_output=True, text=True)
    if not os.path.isfile(obj):
        return src
    return obj


def _objcache_load(name: str):
    try:
        with open(os.path.join(_OBJCACHE, name + ".json"), encoding="utf-8") as fh:
            d = json.load(fh)
        return [o for o in d.get("objs", []) if os.path.isfile(o)], list(d.get("stubs", []))
    except (OSError, ValueError):
        return [], []


def _objcache_save(name: str, objs: list[str], stubs: list[str]) -> None:
    try:
        os.makedirs(_OBJCACHE, exist_ok=True)
        dst = os.path.join(_OBJCACHE, name + ".json")
        tmp = f"{dst}.{os.getpid()}.tmp"
        with open(tmp, "w", encoding="utf-8", newline="\n") as fh:
            json.dump({"objs": objs, "stubs": stubs}, fh, indent=1)
        os.replace(tmp, dst)
    except OSError:
        pass


def _tree_digest() -> str:
    """Digest of every compiled object's (path, size, mtime), computed once per process.

    A cached harness exe is only reused while the objects it was linked against are unchanged, so this is the
    correctness half of the cache: any rebuild, edit or touch changes the digest and forces a relink. Without it, a
    content cache would be the stale-object bug with extra steps -- the failure that made anon_auth segfault on correct
    source.
    """
    global _TREE_DIGEST
    if _TREE_DIGEST is not None:
        return _TREE_DIGEST
    h = hashlib.sha256()
    for root in ("src", "lib"):
        for dirpath, dirs, files in os.walk(os.path.join(REPO, root)):
            dirs[:] = [d for d in dirs if d not in ("tests", "build", "node_modules", ".git", ".ccache")]
            for f in sorted(files):
                if not f.endswith(".o"):
                    continue
                p = os.path.join(dirpath, f)
                try:
                    st = os.stat(p)
                except OSError:
                    continue
                h.update(p.encode("utf-8", "replace"))
                h.update(f"{st.st_size}:{int(st.st_mtime)}".encode())
    _TREE_DIGEST = h.hexdigest()
    return _TREE_DIGEST


_TREE_DIGEST: str | None = None
_OBJ_SET: str | None = None


def _obj_set_digest() -> str:
    """Digest of the SET of object paths in the tree (names only, no mtimes).

    Adding or removing an object can change which symbols are available and therefore which stubs a harness needs, so a
    change in the set invalidates every harness. Rebuilding an EXISTING object cannot: the symbol it defines was already
    in the index and its object was already linked or stubbed. Names only -- that is the whole point, because the 466-byte
    .o stub files get new mtimes constantly.
    """
    global _OBJ_SET
    if _OBJ_SET is not None:
        return _OBJ_SET
    names = []
    for root in ("src", "lib"):
        for dirpath, dirs, files in os.walk(os.path.join(REPO, root)):
            dirs[:] = [d for d in dirs if d not in ("tests", "build", "node_modules", ".git", ".ccache")]
            for f in files:
                if f.endswith(".o"):
                    names.append(os.path.join(dirpath, f).lower())
    _OBJ_SET = hashlib.sha256("\n".join(sorted(names)).encode("utf-8", "replace")).hexdigest()
    return _OBJ_SET


def _objs_digest(name: str) -> str:
    """Digest of THIS area's declared inputs: the objects it links, plus the object set.

    _tree_digest() hashed every object's mtime, so rebuilding 17 unrelated objects forced all 2,504 harnesses to relink --
    the ledger spent 82% of its wall clock in the build phase (8,404 s of CPU over 10,211 s of worker-wall) to redo work
    whose inputs had not changed. This is the action-input hash instead: an area rebuilds when something IT links moved.
    Falls back to the whole tree when no link record exists yet.
    """
    objs, stubs = _objcache_load(name)
    if not objs:
        return _tree_digest()
    h = hashlib.sha256()
    h.update(_obj_set_digest().encode())
    for p_ in sorted(objs):
        try:
            st = os.stat(p_)
        except OSError:
            return _tree_digest()
        h.update(os.path.basename(p_).encode("utf-8", "replace"))
        h.update(f"{st.st_size}:{int(st.st_mtime)}".encode())
    h.update(b"|stubs:")
    h.update(",".join(sorted(stubs)).encode("utf-8", "replace"))
    return h.hexdigest()


def build(name: str) -> tuple[str | None, str]:
    """Compile the harness, LINKING every symbol a shipped object defines, stubbing only true foreigners."""
    exe = os.path.join(BIN, name + ".exe")
    stub = os.path.join(BIN, name + "_stubs.c")
    # SLERMES_COV builds the area with --coverage so gcov can say which port branches the fixture never reaches. A
    # coverage build must NOT reuse the object cache (those .o files carry no counters) and must not be reused itself.
    cov = bool(os.environ.get("SLERMES_COV"))
    harness = os.path.join(TESTS, f"t_port_{name}.c")
    if not os.path.isfile(harness):
        return None, "no harness"
    # Content-addressed reuse. Every build recompiled from scratch (measured 1.3-3.2s each, and build is 619% of wall in
    # a wave), yet a wave rebuilds the same harness against the same objects that produced the previous exe. The key
    # covers the harness BYTES plus a digest of the whole object tree, so it is exact rather than mtime-guesswork.
    keyf = exe + ".key"
    _key = None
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
    if _DUP and wanted:
        # Prefer the definer whose basename matches a source the harness itself includes: that is the module the gate
        # is about, and the other definer is a twin/port copy. Deterministic where the raw walk order was not.
        stems = {os.path.splitext(os.path.basename(w))[0].lower() for w in wanted}
        idx = dict(idx)
        for sym, defs in _DUP.items():
            for o in defs:
                if os.path.splitext(os.path.basename(o))[0].lower() in stems:
                    idx[sym] = o
                    break
    # The cache key must cover what the compile actually reads. Harnesses here are often INCLUSION compiles
    # (`#include "gateway_flow3.c"`), so the ported source is not one of the .o files the tree digest walks -- editing
    # src/cli/gateway_flow3.c left the key unchanged and the stale exe was served again. That is the stale-object bug
    # this cache was written to prevent, wearing a new coat.
    try:
        _h = hashlib.sha256(open(harness, "rb").read()).hexdigest()
        _inc_h = hashlib.sha256()
        for _d in [x for i, x in enumerate(extra_inc) if i and extra_inc[i - 1] == "-I"]:
            for _w in wanted:
                _cand = os.path.join(_d, _w)
                if os.path.isfile(_cand):
                    try:
                        _inc_h.update(_w.encode())
                        _inc_h.update(open(_cand, "rb").read())
                    except OSError:
                        pass
                    break
        _key = f"{_h}|{_objs_digest(name)}|{len(INCLUDES)}|{_inc_h.hexdigest()}"
    except OSError:
        _key = None
    if cov:
        _key = None
    if _key and os.path.isfile(exe) and os.path.isfile(keyf):
        try:
            if open(keyf, encoding="utf-8").read().strip() == _key:
                return exe, ""
        except OSError:
            pass
    objs: list[str] = [harness, _gate_json_obj(INCLUDES)]
    stubs: list[str] = []
    _c_objs, _c_stubs = _objcache_load(name)
    if cov and _c_objs:
        # Coverage needs the port's own sources compiled with counters. The cached .o files have none, and dropping them
        # entirely breaks the link for every area that is not a single translation unit. So recompile each cached object
        # from its .c sibling into a separate directory and link against those instead.
        covdir = os.path.join(BIN, "covobj")
        os.makedirs(covdir, exist_ok=True)
        rebuilt = []
        for o in _c_objs:
            src = o[:-2] + ".c" if o.endswith(".o") else ""
            if src and os.path.isfile(src):
                co = os.path.join(covdir, os.path.basename(src)[:-2] + ".o")
                if not (os.path.isfile(co) and os.path.getmtime(co) >= os.path.getmtime(src)):
                    res = subprocess.run(list(CC) + ["-c", "--coverage"] + [src] + INCLUDES + extra_inc + ["-o", co],
                                         cwd=REPO, capture_output=True, text=True)
                    if res.returncode != 0:
                        rebuilt = None
                        break
                rebuilt.append(co)
            elif src:
                rebuilt = None
                break
        if rebuilt is not None and len(rebuilt) == len(_c_objs):
            _c_objs = rebuilt
    if _c_objs:
        objs += [o for o in _c_objs if o not in objs]
    if _c_stubs:
        # A cached stub list can name a PROTECTED symbol (service_manager cached a stub for its own subject). The
        # protection used to be applied only when choosing NEW stubs, so a poisoned cache re-applied it forever.
        _c_stubs = [m for m in _c_stubs if not any(m.startswith(_p) for _p in PROTECTED_PREFIXES)]
        stubs = list(_c_stubs)
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))
    for _ in range(200):
        extra = ([stub] if stubs else []) + objs[2:]
        cmd = list(CC) + objs[:2] + extra + INCLUDES + extra_inc + (["--coverage", "-dumpdir", BIN + os.sep] if cov else []) + ["-o", exe, "-lws2_32",
                                                          "-LC:/winlibs/extra-libs",
                                                          "-lpcre2-8", "-ltre", "-lz", "-lcrypto", "-lssl"]
        res = subprocess.run(cmd, cwd=REPO, capture_output=True, text=True)
        if res.returncode == 0 and os.path.isfile(exe):
            if not cov:
                _objcache_save(name, objs[2:], stubs)
            if _key:
                try:
                    with open(keyf, "w", encoding="utf-8", newline="\n") as _fh:
                        _fh.write(_key)
                except OSError:
                    pass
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
            # The last line of a failed link is always "collect2.exe: error: ld returned 1 exit status",
            # which says nothing. Report the line that carries the reason (multiple definition, duplicate,
            # relocation) instead, so a link failure is diagnosable from the bake summary alone.
            lines = [l for l in res.stderr.strip().splitlines() if l.strip()]
            reason = ""
            for l in lines:
                low = l.lower()
                if ("multiple definition" in low or "duplicate" in low or "relocation" in low
                        or "cannot find" in low or "incompatible" in low):
                    reason = l
                    break
            if not reason:
                reason = lines[0] if lines else "?"
            other = [l for l in lines if l != reason and "collect2.exe" not in l]
            tail = (" | also=" + other[0][:90]) if other else ""
            return None, ("link: " + reason.replace(str("C:/winlibs"),"")[:260] + (" | missing=" + ",".join(missing[:4]) if missing else "") + tail)
        stubs += stubable
        with open(stub, "w", encoding="utf-8", newline="\n") as fh:
            fh.write("\n".join(f"void *{m}(void) {{ return 0; }}" for m in stubs))
    return None, "link rounds did not converge"


def _isolated_env(oracle_path):
    """Per-area isolation, opt-in.

    Several oracles refuse to run without it (`check_isolation`: HOME must equal SLERMES_HOME and be a real dir) and
    several fixtures derive case paths from $HOME/$SLERMES_HOME. Running the harness and the oracle under the SAME
    fresh temp dir makes the expansion identical on both sides -- the mismatch was never the port, it was two
    processes expanding different directories. Opt-in via a `# ISOLATED_ENV` marker (or the guard's own error
    string), because a global change would rewrite every expectation that embeds a real home path.
    """
    try:
        src = open(oracle_path, encoding="utf-8", errors="replace").read()
    except OSError:
        return None, None
    if "# ISOLATED_ENV" not in src and "HARNESS-ENV not isolated" not in src:
        return None, None
    d = tempfile.mkdtemp(prefix="bakeenv_")
    env = dict(os.environ, HOME=d, SLERMES_HOME=d, USERPROFILE=d, PYTHONIOENCODING="utf-8", PYTHONUTF8="1")
    return env, d


def main() -> int:
    args = sys.argv[1:]
    write = "--write" in args
    only = []
    limit = None
    offset = 0
    for i, a in enumerate(args):
        if a == "--only" and i + 1 < len(args):
            only.append(args[i + 1])   # repeatable: `--only a --only b` selected only `b` and silently baked one area
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
        if a == "--offset" and i + 1 < len(args):
            offset = int(args[i + 1])

    os.makedirs(BIN, exist_ok=True)
    names = discover()
    if only:
        only = set(only)
        names = [n for n in names if any(n == o or o in n for o in only)]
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
        # Two bakers at once corrupt each other: shared objects, shared objcache, a half-written exe. The symptom is
        # indistinguishable from a dead area (FATAL missing defs / FileNotFoundError / <no output>) and it does not
        # reproduce alone. Hold the advisory lock across build+run; it is fail-open, so a stuck holder cannot wedge this.
        with bake_lock(wait_s=120.0):
            exe, why = build(n)
        if not exe:
            build_failed += 1
            failures.append((n, why))
            continue
        _oenv, _odir = _isolated_env(os.path.join(TESTS, "oracle_" + n + ".py"))
        out = subprocess.run([exe], input=cases, capture_output=True, env=_oenv)
        # Two harness shapes exist. One reads cases on stdin; the other takes the fixture PATH as argv[1]
        # and says so on stderr ("usage: <exe> <cases.in>") when it has no argument. Feeding the second
        # shape on stdin measures nothing, and the census then reports a harness that is never graded.
        # Retry with the fixture as argv[1] -- written to a temp file, since the fixture itself is the
        # caller's bytes and an argv-mode fixture is one JSON array, not JSONL.
        _argv_mode = False
        if out.returncode != 0 and not out.stdout.strip() and b"usage:" in (out.stderr or b"").lower():
            with tempfile.NamedTemporaryFile(delete=False, suffix=".json") as _tf:
                _tf.write(cases)
                _case_path = _tf.name
            try:
                out = subprocess.run([exe, _case_path], capture_output=True, env=_oenv)
                _argv_mode = True
            finally:
                with suppress(OSError):
                    os.unlink(_case_path)
        if out.returncode != 0 or not out.stdout.strip():
            build_failed += 1
            failures.append((n, f"harness produced nothing (rc={out.returncode})"))
            continue
        # A fixture is never written with lines nobody can parse. The count check alone let update_pause_record through:
        # 279 lines in, 279 lines out, and 61 of them invalid -- the harness printed "(null)" for a NULL body and
        # "null0" for a failed parse. Line count equality is not validity.
        _out_bad = 0
        for _l in out.stdout.decode("utf-8", "replace").split("\n"):
            if not _l.strip():
                continue
            try:
                json.loads(_l)
            except Exception:
                _out_bad += 1
        if _out_bad and write:
            build_failed += 1
            failures.append((n, f"harness emitted {_out_bad} unparseable line(s); refusing to write the fixture"))
            continue
        if not _argv_mode and cases.count(b"\n") != out.stdout.count(b"\n"):
            # A count change is usually a genuine case-table change and must fail. But it can also be the ONE case where
            # the fixture is the broken side: a harness that wrote raw control characters inside JSON strings split a
            # single case across several physical lines, and every consumer then silently skipped those lines. There is
            # no way to heal that fixture while this guard refuses to write, so the corruption is permanent -- which is
            # exactly what happened to 37 harnesses whose escaper predated the \t case.
            # Discriminator: if the OLD fixture contains lines that are not even valid JSON, the fixture is the defect.
            import json as _json
            _old_bad = 0
            for _l in cases.decode("utf-8", "replace").split("\n"):
                if not _l.strip():
                    continue
                try:
                    _json.loads(_l)
                except ValueError:
                    _old_bad += 1
            _new_bad = 0
            for _l in out.stdout.decode("utf-8", "replace").split("\n"):
                if not _l.strip():
                    continue
                try:
                    _json.loads(_l)
                except ValueError:
                    _new_bad += 1
            # FAN-OUT, not corruption: several harnesses emit one record per ELEMENT of a fixture case (prompt_builder
            # fans 33 cases into 64 records). The old rule assumed one fixture line -> one output line, so a legitimate
            # fan-out looked exactly like a corrupted fixture and was refused forever. A fan-out is safe to accept when
            # the new output is entirely parseable AND every func it emits is a func the fixture asked for.
            _fanout_ok = False
            if write and not _new_bad and out.stdout.count(bytes([10])) > cases.count(bytes([10])):
                def _funcs(blob):
                    seen = set()
                    for _l in blob.decode("utf-8", "replace").splitlines():
                        _l = _l.strip()
                        if not _l:
                            continue
                        try:
                            _d = _json.loads(_l)
                        except ValueError:
                            return None
                        if isinstance(_d, dict):
                            for _k in ("func", "fn", "op", "tag"):
                                if isinstance(_d.get(_k), str):
                                    seen.add(_d[_k])
                    return seen
                _ask, _emit = _funcs(cases), _funcs(out.stdout)
                _fanout_ok = _ask is not None and _emit is not None and _emit <= _ask

            if write and ((_old_bad and not _new_bad) or _fanout_ok):
                with open(fixture, "wb") as fh:
                    fh.write(out.stdout)
                _why = (f"{_old_bad} unparseable lines" if _old_bad
                        else f"fan-out {cases.count(bytes([10]))} -> {out.stdout.count(bytes([10]))}")
                print(f"  REPAIRED {n:38s} corrupt fixture ({_why}) -> "
                      f"{out.stdout.count(bytes([10]))} cases")
                cases = out.stdout
            else:
                build_failed += 1
                failures.append((n, "case count changed: %d -> %d"
                                 % (cases.count(b"\n"), out.stdout.count(b"\n"))))
                continue
        baked += 1
        # argv-mode fixtures are ONE JSON array (the harness's input shape), never the harness's JSONL
        # output; rewriting them here would destroy every case the area is supposed to measure.
        if write and not _argv_mode:
            with open(fixture, "wb") as fh:
                fh.write(out.stdout)
        oracle = os.path.join(TESTS, f"oracle_{n}.py")
        if not os.path.isfile(oracle):
            failures.append((n, "no oracle"))
            continue
        # UTF-8 stdout for the oracle. Under bake its stdout is a pipe whose encoding is the locale (cp1252 here), so any
        # case that echoes a non-ASCII character made the oracle die with UnicodeEncodeError printing its own verdict --
        # and the area was reported as "<no output>" while the identical pair ran green from a shell that had
        # PYTHONUTF8 set. Two areas sat in that state.
        grade = oracle_client.grade(oracle, out.stdout, python=PYBIN, env=_oenv,
                                    argv=[PYBIN, oracle], timeout=180)
        if _odir:
            shutil.rmtree(_odir, ignore_errors=True)
        tail = (grade.stdout.decode("utf-8", "replace").strip().splitlines() or ["<no output>"])
        tail = tail[-1] if isinstance(tail, list) else tail
        if not tail.startswith("ORACLE "):
            # The verdict is the product, not the stream it was printed on. An oracle that writes its ORACLE line to
            # stderr (a stray print, a warning handler) reported "<no output> [rc=0 ... err=ORACLE ...]" -- the number
            # was right there and the console showed it as missing, which is how a future red would go unread.
            for _ln in reversed(grade.stderr.decode("utf-8", "replace").strip().splitlines()):
                if _ln.startswith("ORACLE "):
                    tail = _ln
                    break
        if grade.returncode != 0 or tail == "<no output>":
            # "<no output>" alone says nothing: it hid an oracle that had printed to stderr and exited non-zero, and two
            # areas sat "failing" while the identical harness-and-oracle pair ran green by hand. Report the bytes.
            err = grade.stderr.decode("utf-8", "replace").strip().splitlines()[-1:] or ["<no stderr>"]
            tail = f"{tail} [rc={grade.returncode} out={len(out.stdout)}B err={err[0][:90]}]"
        if grade.returncode == 0:
            graded_ok += 1
            print(f"  OK    {n:44s} {tail[:70]}")
        else:
            graded_bad += 1
            failures.append((n, tail[:90]))

    print(f"\nbaked={baked} oracle_ok={graded_ok} oracle_fail={graded_bad} build_failed={build_failed}")
    # PERSIST the names. A count is not a work item: a full-tree bake reported "oracle_fail=13" and the only copy of
    # which 13 was a stdout line that a `grep baked=` threw away. The file is the record; the console is a convenience.
    try:
        _bf = os.path.join(REPO, ".testbin", "bake_failures.txt")
        with open(_bf, "w", encoding="utf-8", newline="\n") as fh:
            fh.write(f"baked={baked} oracle_ok={graded_ok} oracle_fail={graded_bad} build_failed={build_failed}\n")
            for n, why in failures:
                fh.write(f"{n}\t{why}\n")
    except OSError as exc:
        print(f"  (could not write .testbin/bake_failures.txt: {exc})")
    if failures:
        print("did NOT reach a green oracle (reported, not skipped):")
        for n, why in failures[:40]:
            print(f"  {n:44s} {why}")
    return 0 if (graded_bad == 0 and build_failed == 0) else 1


if __name__ == "__main__":
    raise SystemExit(main())
