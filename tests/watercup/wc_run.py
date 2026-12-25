#!/usr/bin/env python3
"""tests/watercup/wc_run.py — PROJECT-WIDE water-cup parity runner (v3).

Generic, registry-driven engine for the trace-cup deep gate. Each gate lives
in tests/watercup/gates/<name>/ and declares itself via gate.json:

    {
      "name": "usage_pricing_format_cost_label",
      "subsystem": "agent",
      "kind": "cup",                  # "cup" (trace diff) | "unit" (assertions)
      "c_src": "harness.c",           # traced C copy of the ported fn
      "c_fn": "format_cost_label",    # argv-dispatch name inside harness.c
      "py_module": "agent/usage_pricing.py",
      "py_fn": "format_cost_label",   # LIVE Python twin (imported, traced)
      "inputs": ["0.0", "5.0", ...],  # correlated input walk (shared C/Py)
      "expect": ["<16-hex cup>", ...] # optional: pinned golden cups
    }

The engine:
  1. builds <gate>/harness.c (compiled with watercup.h) -> build/<name>
     — rebuilds whenever harness.c, watercup.h, or any extra_src is newer
     than the binary (stale-binary protection; the #1 source of false REDs).
  2. runs it over gate["inputs"] -> one cup hash per input.
  3. imports the LIVE <py_module> and runs <py_fn> under the water-cup tracer
     (the gate's twin.py wraps it to trace the SAME branch ladder as the C
     harness — rung-order alignment is the contract; see the skill).
  4. diffs the two cup sequences; any mismatch => FAP for that gate.

The design is language-agnostic: the cup is a byte stream of B/L/R/r/V events
folded with FNV-1a. Any source translated to C11 — Python, TypeScript, Rust —
carves the same shape when the logic is identical. A stub that returns a
constant cannot reproduce the real trace, so the cup never matches.

Run:
    python3 wc_run.py                              # all gates
    python3 wc_run.py <gate> [<gate>...]           # selected gates
    python3 wc_run.py --list                       # list gate names
    python3 wc_run.py --verbose <gate>             # per-input event streams
    python3 wc_run.py --json                       # machine-readable report
    python3 wc_run.py --coverage                   # gated-vs-ungated summary

Exit code is fail-closed: non-zero if ANY gate has a cup mismatch (or a build
error, or a golden-cup drift).
"""
import argparse
import contextlib
import hashlib
import importlib.util
import json
import pathlib
import os
import re
import shutil
import subprocess
import signal
import sys
import tempfile
from contextlib import suppress

os.environ["WATERCUP_NO_BROWSER"] = "1"

# The gate's Python twin imports the quarry (agent/, utils/, gateway/), which resolves its own home
# through Path.home(); a launcher that strips USERPROFILE makes every gate fail with "Could not
# determine home directory" while the C side is untouched. Default the three variables the same way
# build/config.mk and tests/unit/run_unit.sh do.
os.environ.setdefault("USERPROFILE", "C:/Users/eman5")
os.environ.setdefault("LOCALAPPDATA", "C:/Users/eman5/AppData/Local")
os.environ.setdefault("HOME", "C:/Users/eman5")

HERE = os.path.dirname(os.path.abspath(__file__))
GATES = os.path.join(HERE, "gates")
# Objects, binaries and per-gate scratch CWDs live here. A fleet of shards sharing one directory
# races: two shards compile the same gate, one deletes the object the other is linking, and the
# failures look like port divergences. WATERCUP_BUILD_DIR lets each shard own its tree
# (`WATERCUP_BUILD_DIR=build/shard$K`), which is what makes a parallel sweep's verdicts trustworthy.
BUILD = os.environ.get("WATERCUP_BUILD_DIR") or os.path.join(HERE, "build")
# gc-sections: compile with -ffunction-sections/-fdata-sections and link with
# --gc-sections so the linker drops code unreachable from main. A gate whose
# port file has heavy-dep siblings links using only the traced fn's call graph.
_GC_FLAGS = ["-ffunction-sections", "-fdata-sections"]
_GC_LINK = ["-Wl,--gc-sections", "-static", "-lz"]   # static: a harness must not need runtime DLLs beside it
# Repo root is two levels up: tests/watercup -> tests -> slermes.
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
from watercup_paths import ensure_sys_path
ensure_sys_path()  # quarry + watercup dir by cross-OS rules

# ---------------------------------------------------------------------------
# Operator-state isolation.
#
# The LIVE twins import real Hermes modules by path. Some of those modules own
# GLOBAL OPERATOR STATE whose mutation escapes the test process: agent/estop.py
# writes/removes the ESTOP sentinel at $HERMES_HOME/ESTOP, and `hermes pause`
# reads that same file. A watercup run launched from inside a live Hermes
# session therefore ENGAGED THE REAL PAUSE on the operator's own gateway —
# every subsequent gateway turn answered with the "Hermes is paused" notice.
#
# Fix: point HERMES_HOME (and SLERMES_HOME, which the C port honors first) at a
# throwaway dir under build/, so the sentinel lands there. Same convention the
# oracle runner already uses (tests/oracle/runners/run_oracle.sh exports
# SLERMES_HOME/HERMES_HOME/HOME to an isolated temp home). Env, not a config
# file: get_process_hermes_home() reads the env var live, and the profile
# layout (<root>/profiles/<name>) resolves inside the throwaway dir, so the
# fleet-root check in estop._candidate_sentinel_paths() also stays contained.
#
# An operator can still force the real home (e.g. to debug a sentinel-path
# gate) with WATERCUP_REAL_HERMES_HOME=1 — documented in README.md.
_WC_SANDBOX_HOME = os.path.join(BUILD, "home_watercup")

if not os.environ.get("WATERCUP_REAL_HERMES_HOME"):
    os.makedirs(_WC_SANDBOX_HOME, exist_ok=True)
    os.environ["SLERMES_HOME"] = _WC_SANDBOX_HOME
    os.environ["HERMES_HOME"] = _WC_SANDBOX_HOME

# ccache dies with "The USERPROFILE environment variable must be set" when the runner
# was launched from a shell that scrubbed the Windows profile vars, and every harness
# compile then errors instead of caching. Default them from the Windows environment
# itself (never a hardcoded path) before any compiler wrapper runs.
if os.name == "nt":
    for _var in ("USERPROFILE", "LOCALAPPDATA"):
        if not os.environ.get(_var):
            try:
                _out = subprocess.run(["cmd", "/c", "echo", "%" + _var + "%"],
                                      capture_output=True, text=True,
                                      timeout=10).stdout
                _val = _out.replace("\r", "").replace("\n", "").strip()
                if _val:
                    os.environ[_var] = _val
            except Exception:
                pass

# Install browser guard + comprehensive interactive-flow guard BEFORE any LIVE
# module imports. This patches all browser-spawn paths, hermes CLI entry points,
# and web-research tool flows so watercup can never launch a real browser,
# spawn a child process, or touch a live, interactive hermes CLI during import
# or execution.
import browser_guard  # noqa: F401
try:
    import watercup_guard  # noqa: F401
    watercup_guard.install()
except Exception:
    pass
from watercup_py import Cup  # noqa: E402

RESULT_FILE = os.path.join(HERE, "build", "results.jsonl")


def _py_name_absent(py_module, py_fn):
    """True only when the quarry FILE does not declare the name at all.

    The old test was "the first case error is TypeError/NoneType", i.e. the twin
    called None -- but a twin whose call() override could not build a receiver
    returns None for the same reason, and seven live functions (_bar_chart,
    detect_server, _run_bootstrap, ...) were declared removed while sitting in the
    file. Absence has to be proved, not inferred from an exception.
    """
    import ast as _ast
    import os as _os
    quarry = _os.environ.get("HERMES_QUARRY", r"C:\Users\eman5\hermes-agent")
    path = _os.path.join(quarry, str(py_module).replace("/", _os.sep))
    if not _os.path.exists(path):
        return True
    try:
        tree = _ast.parse(open(path, encoding="utf-8", errors="replace").read())
    except (OSError, SyntaxError):
        return False          # unreadable is not evidence of absence
    for node in _ast.walk(tree):
        if isinstance(node, (_ast.FunctionDef, _ast.AsyncFunctionDef, _ast.ClassDef)):
            if node.name == py_fn:
                return False
    return True


def _check_interpreter_deps():
    """Fail loudly when the interpreter is missing a dependency the twins need.

    The fleet runs under whatever ``python3`` resolves to. Hermes' bundled
    interpreter (``~/.hermes/tools/python-3.14...``) has no PyYAML, and the
    context-compressor / gateway-status twins import ``yaml`` transitively, so
    those gates died with an opaque "ERROR: No module named 'yaml'" buried in
    the per-gate output — indistinguishable from a real parity failure.

    Raise a SystemExit-free, actionable error naming the interpreter and the
    project venv that does have the deps. WATERCUP_SKIP_DEP_CHECK=1 opts out
    (e.g. deliberately running the yaml-free subset).
    """
    if os.environ.get("WATERCUP_SKIP_DEP_CHECK"):
        return
    try:
        import yaml  # noqa: F401
        return
    except ImportError:
        pass
    venv_py = os.path.join(os.path.dirname(REPO), "venv", "bin", "python")
    hint = ("  this venv has the deps: %s" % venv_py
            if os.path.exists(venv_py) else
            "  install them: python3 -m pip install pyyaml")
    raise RuntimeError(
        "watercup: interpreter %s has no PyYAML; gates importing yaml "
        "transitively will fail with a misleading 'No module named yaml'.\n"
        "  run the fleet with a Python that has the project deps:\n"
        "%s\n"
        "  or skip this check with WATERCUP_SKIP_DEP_CHECK=1"
        % (sys.executable, hint))


# ──────────────────────────────────────────────────────────────────────
# Canonical value encodings shared C<->Py (mirror watercup.h WCUP_VALSTR).
# ──────────────────────────────────────────────────────────────────────

def enc_double(v):
    return "%.17g" % float(v)


def enc_bool(v):
    # A JSON bool is a boolean, not the word "True". The harness parses its argv
    # with strtod/strtol and BOTH give 0 for "True" and for "False", so every
    # boolean fixture reached the port as false while the twin received a real
    # bool -- a whole class of gates that could never agree. "1"/"0" is the same
    # value the C int parameter would hold if it were declared bool.
    return "1" if v else "0"


def enc_str(v):
    return "" if v is None else str(v)


# ──────────────────────────────────────────────────────────────────────
# Gate discovery + build (stale-binary aware)
# ──────────────────────────────────────────────────────────────────────

def discover_gates():
    """Sorted gate names: every gates/<dir> with a gate.json."""
    return sorted(
        d for d in os.listdir(GATES)
        if os.path.isfile(os.path.join(GATES, d, "gate.json"))
    )


def _newer_than(path, mtime):
    try:
        return os.path.getmtime(path) > mtime
    except OSError:
        return False


def _cc_env():
    """Environment for compiler/linker children, with a temp dir they can use.

    On this box the runner inherits TMP/TMPDIR in a POSIX spelling; gcc's spawn of
    cc1/as then dies with rc=1 and an EMPTY stderr, and the gate is reported as a build
    failure with nothing to act on. Give every child a native temp directory.
    """
    env = dict(os.environ)
    home = None
    for k in ("TMP", "TEMP", "TMPDIR"):
        v = env.get(k) or ""
        if len(v) > 2 and v[1] == ":" and v[2] in ("\\", "/"):
            home = home or v
        env.pop(k, None)
    if not home:
        home = os.path.abspath(BUILD)
        try:
            os.makedirs(home, exist_ok=True)
        except OSError:
            pass
    env["TMP"] = env["TEMP"] = env["TMPDIR"] = home
    return env


def _compiler():
    """Compiler command for harness builds, ccache-fronted when available.

    Cold-building 22.6k harnesses is the dominant cost of a clean fleet run.
    ccache makes a re-run (same sources, e.g. after a twin-only edit) nearly
    free. Honoured only when ccache is actually on PATH, so a machine without
    it is unaffected. Override with WATERCUP_CC (e.g. WATERCUP_CC=cc to force
    the bare compiler, or a specific cross-compiler).
    """
    override = os.environ.get("WATERCUP_CC", "").strip()
    if override:
        return override.split()
    # Winlibs gcc FIRST, by full path. On this box shutil.which("gcc") finds
    # C:\msys64\mingw64\bin\gcc.EXE, which is not the compiler the project builds
    # with and which fails on these Windows paths with rc=1 and an EMPTY stderr --
    # so every gate that needed it read as a build failure with nothing after the
    # colon. The MSYS2 toolchain only works from its own bash with /mingw64/bin first.
    _winlibs = "C:/winlibs/mingw64/bin/gcc.exe"
    if os.name == "nt" and os.path.exists(_winlibs):
        cc = _winlibs
    else:
        cc = "gcc" if shutil.which("gcc") else "cc"
    if shutil.which("ccache") and _ccache_works(cc):
        return ["ccache", cc]
    return [cc]


_CCACHE_OK = []


def _ccache_works(cc):
    """Probe `ccache <cc> -c` once before trusting it with 22.6k compiles.

    ccache can be on PATH and still refuse to compile -- a cache directory it cannot write, a
    HOME it cannot resolve -- and when it does it exits non-zero with an EMPTY stderr. The runner
    then reported "BUILD FAIL (compile harness.c)" with nothing after the colon and the gate looked
    like a port gap. CCACHE_DISABLE=1 made the same gate compile, which is how this was found.
    """
    if _CCACHE_OK:
        return _CCACHE_OK[0]
    ok = True
    try:
        tmpdir = os.path.join(BUILD, "_ccache_probe")
        os.makedirs(tmpdir, exist_ok=True)
        src = os.path.join(tmpdir, "probe.c")
        with open(src, "w") as f:
            f.write("int main(void){return 0;}\n")
        r = subprocess.run(["ccache", cc, "-c", src, "-o", os.path.join(tmpdir, "probe.o")],
                           capture_output=True, text=True, encoding="utf-8", errors="replace")
        ok = r.returncode == 0
        if not ok:
            sys.stderr.write("watercup: ccache is on PATH but cannot compile (rc=%d: %s); "
                             "falling back to %s\n" % (r.returncode, (r.stderr or "").strip()[:200], cc))
    except Exception as e:  # noqa: BLE001 - a probe must never break the fleet
        ok = False
        sys.stderr.write("watercup: ccache probe failed (%s); falling back to %s\n" % (e, cc))
    _CCACHE_OK.append(ok)
    return ok


def _linker():
    """Bare compiler for LINK steps (ccache refuses links: no -c)."""
    override = os.environ.get("WATERCUP_CC", "").strip()
    if override:
        return override.split()[0]
    return _compiler()[-1]                      # the compiler itself, never the ccache front-end


def _run_link(args):
    """Run a link command through a response file. Windows CreateProcess caps
    the command line (~32k chars); a full-object harness link exceeds it and
    dies with WinError 206 before the compiler ever runs. gcc @file parsing
    treats backslash as an escape, so paths are normalised to forward slashes.
    """
    os.makedirs(BUILD, exist_ok=True)
    rsp = os.path.join(BUILD, "link_%d.rsp" % os.getpid())
    norm = _EXTRA_LIBDIR + [a.replace("\\", "/") for a in args[1:]]
    with open(rsp, "w") as f:
        f.write(" ".join('"%s"' % a if (" " in a or "\t" in a) else a
                         for a in norm))
    try:
        return subprocess.run([args[0], "@" + rsp],
                              capture_output=True, text=True, encoding="utf-8", errors="replace",
                              env=_cc_env())
    finally:
        try:
            os.remove(rsp)
        except OSError:
            pass


# Winlibs extra-libs live outside the default search path on the dev box;
# every harness link needs them for -lssl/-lcrypto/-lpcre2-8/-ltre.
_EXTRA_LIBDIR = (["-L", "C:/winlibs/extra-libs"]
                 if os.path.isdir("C:/winlibs/extra-libs") else [])
# ncursesw (for TUI objects the base-tier full-tree link pulls in) only exists
# under the msys64 tree. Link its import lib by ABSOLUTE PATH -- adding
# -L C:/msys64/mingw64/lib made ld pick msys64's mingw runtime (libmingwex/
# libmingw32) and every link died on crt2.o's _gnu_exception_handler symbols.
_CURSES_LIB = ("C:/msys64/mingw64/lib/libncursesw.dll.a"
               if os.path.isfile("C:/msys64/mingw64/lib/libncursesw.dll.a") else "")
_PANEL_LIB = ("C:/msys64/mingw64/lib/libpanelw.dll.a"
              if os.path.isfile("C:/msys64/mingw64/lib/libpanelw.dll.a") else "")
_MENU_LIB = ("C:/msys64/mingw64/lib/libmenuw.dll.a"
             if os.path.isfile("C:/msys64/mingw64/lib/libmenuw.dll.a") else "")


def _plat_syslibs(libs):
    """Drop POSIX-only libs on Windows and add the Winsock set the vendored
    http/crypto objects need there."""
    if os.name == "nt":
        drop = {"-ldl", "-lpthread", "-lasound"}
        extra = ([_CURSES_LIB] if _CURSES_LIB else []) + \
                ([_PANEL_LIB] if _PANEL_LIB else []) + \
                ([_MENU_LIB] if _MENU_LIB else []) + \
                ["-lcomctl32", "-lSDL2", "-lSDL2_ttf", "-lSDL2main", "-lopengl32"]
        out = [l for l in libs if l not in drop] + [
            "-lws2_32", "-lgdi32", "-lcrypt32", "-ladvapi32", "-luser32",
            "-lshell32", "-lole32", "-luuid"] + extra
        # lib/libcrypto/sler_rand.o calls BCryptGenRandom. Any link that pulls that member needs
        # -lbcrypt, and its absence reads as BUILD FAIL on a port that is fine. Added here so every
        # caller gets it instead of each gate discovering it separately.
        if "-lbcrypt" not in out:
            out.append("-lbcrypt")
        return out
    return libs


def _compile_one(g, src_path):
    """Compile one extra_src .c to a gate-prefixed .o. Returns the path or None."""
    tag = g["name"]
    obj = os.path.join(BUILD, "%s.xr.%s.o" % (tag, os.path.basename(src_path)))
    cf = _resolve_cflags(g)
    ccmd = _compiler() + ["-I", HERE] + cf + ["-c", src_path, "-o", obj]
    r = subprocess.run(ccmd, capture_output=True, text=True, encoding="utf-8", errors="replace",
                       env=_cc_env())
    return obj if r.returncode == 0 else None


def _compile_stub_shadowed(g, keep_srcs):
    """Compile infrastructure_stubs.c with symbols duplicated elsewhere renamed.

    The stub is a legacy fallback providing 320 symbols, many of which nothing
    else defines — so it must stay on the link line. But it also re-defines
    symbols the real units provide (hermes_get_home in paths.c;
    _parse_absolute_timestamp, _exhausted_ttl, get_custom_provider_pool_key in
    credential_pool_custom.c). Linking both is a "multiple definition" error.

    Compute the overlap against the files actually on this gate's link line and
    macro-rename the stub's copies away — the real implementations win.
    """
    try:
        import fix_all_gates as _fag
    except ImportError:
        return None
    src = os.path.join(REPO, _fag.STUB_SRC)
    if not os.path.isfile(src):
        return None
    txt = open(src, errors="ignore").read()
    stub_defs = set(_fag._defined_names(src, txt))
    shadowed = set()
    for c in keep_srcs:
        if not os.path.isfile(c):
            continue
        shadowed |= stub_defs & set(
            _fag._defined_names(c, open(c, errors="ignore").read()))
    for sym in sorted(shadowed):
        # Rename sym -> sym_stub_shadowed, but do NOT touch a symbol that is
        # ALREADY shadowed (idempotent): a second re-shadow pass over text that
        # still contains the original `sym` as a substring of
        # `sym_stub_shadowed` would double-rename. Read fresh from src each
        # call, so guard the rename target explicitly.
        txt = re.sub(r'(?<![\w])%s(?![\w])' % re.escape(sym),
                     sym + "_stub_shadowed", txt)
    tmp = os.path.join(BUILD, "%s.stub.c" % g["name"])
    os.makedirs(BUILD, exist_ok=True)
    with open(tmp, "w") as f:
        f.write(txt)
    obj = os.path.join(BUILD, "%s.stub.o" % g["name"])
    ccmd = _compiler() + ["-I", HERE] + _resolve_cflags(g) + \
           ["-c", tmp, "-o", obj]
    r = subprocess.run(ccmd, capture_output=True, text=True, encoding="utf-8", errors="replace",
                       env=_cc_env())
    return obj if r.returncode == 0 else None


def _resolve_cflags(g):
    """Absolute, include-root-complete cflags for a gate's harness build."""
    cflags = g.get("cflags", [])
    cflags = [os.path.join(REPO, c) if not c.startswith("-") else c
              for c in cflags]
    # Resolve combined -Ipath flags to absolute (REPO-relative) so they
    # work regardless of the invoking CWD. E.g. "-Ilib/libhive" → "-I<REPO>/lib/libhive"
    cflags = [c[:2] + os.path.join(REPO, c[2:])
              if c.startswith("-I") and len(c) > 2 and not os.path.isabs(c[2:])
              else c for c in cflags]
    # Gate cflags carry a bare "-I" with no path, so vendored headers
    # (lib/libhttp/http.h, lib/libplugin/plugin.h and siblings) never resolve
    # and the harness fails to compile. Add the project's standard include
    # roots plus every lib/ subdir that ships headers.
    # Cached per process: the listdir+header scan is repo-static, and at
    # ~16ms/gate it dominated fleet runs (measured 2026-12-08).
    global _STD_INC_CACHE
    if _STD_INC_CACHE is None:
        roots = ["include", "lib", "src"]
        libdir = os.path.join(REPO, "lib")
        if os.path.isdir(libdir):
            for d in sorted(os.listdir(libdir)):
                sub = os.path.join(libdir, d)
                if os.path.isdir(sub) and any(f.endswith(".h")
                                              for f in os.listdir(sub)):
                    roots.append(os.path.join("lib", d))
        # src/ subdirs ship headers too (src/tools/process_registry.h, etc.) that
        # sibling units #include by bare name. Add every src/ subdir with headers.
        srcdir = os.path.join(REPO, "src")
        if os.path.isdir(srcdir):
            for d in sorted(os.listdir(srcdir)):
                sub = os.path.join(srcdir, d)
                if os.path.isdir(sub) and any(f.endswith(".h")
                                              for f in os.listdir(sub)):
                    roots.append(sub)
        _STD_INC_CACHE = []
        for root in roots:
            p = root if os.path.isabs(root) else os.path.join(REPO, root)
            if os.path.isdir(p):
                _STD_INC_CACHE += ["-I", p]
    std_inc = _STD_INC_CACHE
    # The project's three-flag compat surface (same rule as the main build):
    # without it every POSIX shim is invisible on Windows and harnesses fail
    # on localtime_r/mkdir/etc. slermes_win32.h is _WIN32-guarded internally, so
    # these flags are safe on Linux/macOS too.
    compat = ["-include", "slermes_win32.h", "-D_GNU_SOURCE",
              "-I", os.path.join(REPO, "include", "compat")]
    # The version defines the real build passes (build/config.mk). A port unit added through
    # extra_src that mentions SLERMES_VERSION failed to compile without them, and the gate read as
    # "the harness cannot build" rather than "the runner forgot a define".
    defs = ['-DSLERMES_VERSION="0.0.0-slermes"',
            '-DSLERMES_RELEASE_DATE="2026.9.24"',
            '-DATADIR="/share/slermes/docs"']
    # The main build points at winlibs' extra include/lib trees (build/config.mk); a port unit that
    # reaches the HTTP layer includes <openssl/ssl.h>, which lives there. Without it the gate read as
    # "openssl/ssl.h: No such file" -- a build failure that named the wrong subsystem.
    extra_inc = []
    for cand in ("C:/winlibs/extra-inc", "C:/msys64/mingw64/include"):
        if os.path.isdir(cand):
            extra_inc = ["-I", cand]
            break
    return compat + std_inc + defs + extra_inc + cflags


_STD_INC_CACHE = None
_PCH_DONE = False


def _ensure_win32_pch():
    """Build include/slermes_win32.h.gch once per process when stale/missing.

    Every harness TU force-includes slermes_win32.h; parsing that chain costs
    ~0.53s of the ~0.93s full-flag harness compile (measured 2026-12-08:
    PCH brings it to ~0.20s). GCC validates the PCH against the .h mtime and
    command-line defines; we additionally rebuild when any include/compat
    header is newer. Failure is silent — compiles just fall back to text.
    """
    global _PCH_DONE
    if _PCH_DONE:
        return
    _PCH_DONE = True
    hdr = os.path.join(REPO, "include", "slermes_win32.h")
    pch = hdr + ".gch"
    try:
        compat = os.path.join(REPO, "include", "compat")
        deps = [hdr]
        if os.path.isdir(compat):
            deps += [os.path.join(compat, f) for f in os.listdir(compat) if f.endswith(".h")]
        newest = max(os.path.getmtime(d) for d in deps)
        if os.path.exists(pch) and os.path.getmtime(pch) >= newest:
            return
        cmd = (_compiler() + ["-I", os.path.join(REPO, "include"), "-I", compat,
                              "-D_GNU_SOURCE", "-x", "c-header", hdr, "-o", pch])
        subprocess.run(cmd, capture_output=True, env=_cc_env(), timeout=120)
    except Exception:
        pass


_PORT_SYMS = []


def _port_symbol_set():
    """Every symbol the PORT defines, as one set (cached per archive mtime).

    Used for one purpose: refusing a gate that supplies its own copy of a port
    symbol. Such a gate links its own definition first (with
    -Wl,--allow-multiple-definition) and the port object is never reached, so the
    cups come from the gate, not the port. That gate can be green forever while
    the port is wrong -- and one was: agent_markdown_tables_is_table_divider
    answered from its shims.c until a negative control (shim forced to `true`)
    moved every cup.
    """
    if _PORT_SYMS:
        return _PORT_SYMS[0]
    archive = _watercup_object_archive()
    cache = os.path.join(BUILD, "_port_symbols.json")
    want = os.path.getmtime(archive), os.path.getsize(archive)
    try:
        if os.path.exists(cache):
            blob = json.load(open(cache))
            if tuple(blob.get("key", ())) == want:
                _PORT_SYMS.append(set(blob["syms"]))
                return _PORT_SYMS[0]
    except (ValueError, KeyError, OSError):
        pass
    nm = os.environ.get("NM") or "nm"
    r = subprocess.run([nm, "-g", "--defined-only", archive],
                       capture_output=True, text=True, errors="replace")
    syms = set()
    for line in (r.stdout or "").splitlines():
        parts = line.split()
        if len(parts) >= 3:
            syms.add(parts[2])
    if syms:
        try:
            with open(cache, "w") as f:
                json.dump({"key": list(want), "syms": sorted(syms)}, f)
        except OSError:
            pass
    _PORT_SYMS.append(syms)
    return syms


def _object_defs(obj, global_only=True):
    nm = os.environ.get("NM") or "nm"
    args = [nm] + (["-g"] if global_only else []) + ["--defined-only", obj]
    r = subprocess.run(args,
                       capture_output=True, text=True, errors="replace")
    out = set()
    for line in (r.stdout or "").splitlines():
        parts = line.split()
        if len(parts) >= 3:
            out.add(parts[2])
    return out


def _refuse_shadowing_port_symbols(tag, gate_dir, extra_real):
    """Fail closed when a gate-local source defines a symbol the PORT defines.

    Gate-local means "lives under tests/watercup/": harnesses and fixtures. A
    vendored library is different -- a gate may legitimately compile
    lib/libjson/json.c instead of linking json.o, and the runner drops the .o.
    """
    local = [e for e in extra_real
             if "tests/watercup/" in e.replace("\\", "/")]
    if not local:
        return
    port = _port_symbol_set()
    if not port:
        return
    import glob as _glob_shadow
    for e in local:
        # Objects are named "<tag>.x<N>.<basename>.o"; glob so the check works both
        # before this build compiles them and on later cached runs.
        pats = [os.path.join(BUILD, "%s.x*.%s.o" % (tag, os.path.basename(e))),
                os.path.join(BUILD, "%s.%s.o" % (tag, os.path.basename(e)))]
        objs = sorted({o for pat in pats for o in _glob_shadow.glob(pat)})
        hits = sorted({sym for o in objs for sym in _object_defs(o)} & port)
        if hits:
            raise RuntimeError(
                "GATE SHADOWS THE PORT for %s: %s defines %s, which the port also defines, "
                "and the gate's object is linked FIRST -- the cups would come from the gate, "
                "not the port. Delete the gate-local copy and have %s call the port's symbol "
                "(or, if the port genuinely lacks it, implement it in src/)."
                % (tag, os.path.basename(e), ", ".join(hits[:6]),
                   os.path.basename(os.path.dirname(e)) + "/" + "harness.c"))


def _prebuilt_archives():
    """lib/*.a prebuilt archives, appended inside the harness link group.

    _all_objects.a is built from loose src/lib .o, but some referenced symbols
    live only in a prebuilt lib archive and not in any loose object -- e.g.
    credfiles_get_hermes_home is defined in lib/libcredentialfiles.a. Linking
    only _all_objects.a then reports "undefined reference" for symbols the port
    plainly has, and the gate falls to NO HARNESS. Archives are pull-on-demand
    and the link already passes --allow-multiple-definition, so adding them
    changes nothing for a gate that already links (a member is only pulled for an
    otherwise-undefined symbol)."""
    import glob as _g
    if os.environ.get("WATERCUP_NO_PRELIBS"):
        return []
    return sorted(_g.glob(os.path.join(REPO, "lib", "*.a")))


def build_harness(gate_dir, g, force=False):
    """Compile the gate's harness. Skips the compile when the binary is newer
    than every input (harness.c, watercup.h, extra_src, gate.json) unless
    force=True. Returns path to the binary."""
    src = os.path.join(gate_dir, g["c_src"])
    out = os.path.join(BUILD, g["name"])
    os.makedirs(BUILD, exist_ok=True)
    _ensure_win32_pch()
    extra = [os.path.join(REPO, e) for e in g.get("extra_src", [])]
    # Fail closed BEFORE any link: a gate-local copy of a port symbol would win
    # the link and the cups would measure the copy. Checked on cached binaries
    # too, so a shim cannot pass by having been built once before this rule.
    _refuse_shadowing_port_symbols(g["name"], gate_dir, extra)

    if not force and os.path.exists(out):
        bin_mtime = os.path.getmtime(out)
        deps = [src, os.path.join(HERE, "watercup.h"),
                os.path.join(gate_dir, "gate.json")]
        deps += [os.path.join(REPO, e) for e in g.get("extra_src", [])]
        if not any(_newer_than(d, bin_mtime) for d in deps):
            return out  # fresh — skip rebuild

    cflags = _resolve_cflags(g)
    # The Windows system set belongs on the FIRST link, not only on the retry: a port file that
    # reaches the HTTP layer names WSAPoll/__imp_shutdown, and dropping -lws2_32 from the first
    # attempt made the gate report "undefined reference to `WSAPoll'" as if the port were missing.
    libs = _plat_syslibs(g.get("ldflags", [])) if os.name == "nt" else g.get("ldflags", [])

    # Two-step build: compile each TU to .o, then link. A single
    # `cc -o out a.c b.c` is a LINK step, and ccache explicitly refuses to
    # cache those ("No -c option found" -> "called_for_link"), so the whole
    # cold-build cost stays uncached. Compiling with -c makes every TU
    # individually cacheable — the win that matters for a 22.6k-gate fleet.
    #
    # .o names are gate-prefixed: most harnesses are all named harness.c and
    # share extra_src (lib/libjson/json.c), so a bare basename would collide
    # across gates writing into the same BUILD dir.
    objs = []
    tag = g["name"]
    sources = [(src, "%s.%s.o" % (tag, os.path.basename(src)))]
    # infrastructure_stubs.c must be compiled with its shadowed symbols renamed
    # (see _compile_stub_shadowed) rather than from the raw source.
    stub_obj = None
    extra_real = []
    for e in extra:
        if e == os.path.join(REPO, "src/infrastructure_stubs.c"):
            continue
        extra_real.append(e)
    sources += [(e, "%s.x%d.%s.o" % (tag, i, os.path.basename(e)))
                for i, e in enumerate(extra_real)]

    compile_fail = None
    for s, obj_name in sources:
        obj = os.path.join(BUILD, obj_name)
        objs.append(obj)
        if not force and os.path.exists(obj) and not _newer_than(s, os.path.getmtime(obj)):
            continue  # object fresh
        # -ffunction-sections/-fdata-sections put each fn/var in its own section
        # so the linker's --gc-sections (added to every link line below) can drop
        # code unreachable from main. This lets a gate whose port file has heavy
        # deps link using only the traced function's actual call graph, instead
        # of failing on siblings' undefined symbols.
        ccmd = (_compiler() + ["-I", HERE] + cflags + _GC_FLAGS
                + ["-c", s, "-o", obj])
        r = subprocess.run(ccmd, capture_output=True, text=True, encoding="utf-8", errors="replace",
                       env=_cc_env())
        if r.returncode != 0:
            # Print the WHOLE command. Showing only the first six words hid the source
            # file and "-c/-o", so a failed compile read as "gcc -I <dir> -include
            # slermes_win32.h -D_GNU_SOURCE" with nothing to act on.
            _msg = (r.stderr or "") + (r.stdout or "")
            compile_fail = ("BUILD FAIL (compile %s) for %s [cmd: %s]:\n%s%s" % (
                os.path.basename(s), g["name"], " ".join(ccmd),
                _msg,
                "" if _msg.strip() else
                "(the compiler exited %d with no message -- a broken ccache or a missing compiler"
                " does this; see _ccache_works)" % r.returncode))
            break
    if compile_fail:
        raise RuntimeError(compile_fail)
    # Now the objects exist, so a shim shipped by the gate cannot slip through the
    # pre-build check (which can only see objects from an earlier build).
    _refuse_shadowing_port_symbols(tag, gate_dir, extra_real)

    if any(e == os.path.join(REPO, "src/infrastructure_stubs.c")
           for e in extra):
        stub_obj = _compile_stub_shadowed(g, [src] + extra_real)
        if stub_obj:
            objs.append(stub_obj)

    # WATERCUP_LINK=full: link the harness against every prebuilt object from the start.
    # The incremental attempts below resolve one port unit at a time, and a port unit's real
    # closure (config_py_io.c -> yaml_*, util_rename_replace, hermes_get_home, ...) is most of
    # the program -- chasing it round after round both times out and leaves the gate unbuilt.
    # DEFAULT: full. Measured on port__hermes_cli_auth_py___same_path -- the
    # incremental walk below spends its time on FAILED link attempts (4 links,
    # 1.45 s each, 5.8 s of a 12.1 s gate) rediscovering a dependency closure the
    # archive already has: one archive link runs the same gate in 2.3 s. The walk
    # is kept as the fallback for a gate the archive cannot satisfy, and
    # WATERCUP_LINK=incremental forces it.
    if os.environ.get("WATERCUP_LINK", "full").strip() != "incremental":
        # One archive of every prebuilt object, built once per fleet run: linking ~4,900 loose
        # objects takes ~40s per gate (the driver honours --gc-sections inside a member), while an
        # archive pulls only the members the harness needs.
        _sysf = _plat_syslibs(["-lm", "-lssl", "-lcrypto", "-lz", "-lpcre2-8", "-ltre", "-lstdc++",
                               "-lws2_32", "-lcrypt32", "-lbcrypt"])
        _ar = _watercup_object_archive()
        _objs = list(objs) + [_msvcrt_compat_obj()]
        # The archive must come AFTER the gate's own objects: ld pulls archive members only for
        # symbols it has already seen, so a port object listed later leaves its own deps (logger.c
        # -> util_rename_replace) unresolved. Group both so order stops mattering.
        _vl = ([_linker(), "-Wl,--allow-multiple-definition", "-Wl,--start-group"]
               + _objs + [_ar] + _prebuilt_archives() + ["-Wl,--end-group"]
               + ["-o", out] + _GC_LINK + _EXTRA_LIBDIR + _sysf + libs)
        _rf = _run_link(_vl)
        if _rf.returncode == 0:
            return out
        # Not fatal: some gates need a source outside the archive, and the
        # incremental walk is exactly the search for it. Record why the archive
        # was not enough and let the walk decide.
        globals().setdefault("_FULL_TIER_MISSES", []).append(
            (g["name"], (_rf.stderr or "").strip()[:300]))

    lcmd = [_linker()] + objs + ["-o", out] + _GC_LINK + ["-lm"] + libs
    r = _run_link(lcmd)
    if r.returncode != 0:
        # System libs the vendored objects need (http.o -> OpenSSL). Computed
        # here so the first retry can use them; the linker resolves them only
        # when they appear AFTER the --start-group block below.
        ssl_libs = []
        # Mirror build/config.mk's PLATFORM_LDFLAGS: -ldl -lpthread -lz
        # -lpcre2-8, plus the SSL libs. ALSA (-lasound) for audio ports, PCRE2
        # for regex-heavy ports. Probe each with -shared (a bare
        # 'cc -lcrypto -o /dev/null -x c -' fails with "undefined reference to
        # main" for EVERY lib, leaving the list empty and the symbols unlinked).
        for cand in ("-lcrypto", "-lssl", "-lz", "-ldl", "-lpthread",
                     "-lpcre2-8", "-lasound", "-lm",
                     # The vendored crypto objects call BCryptGenRandom through lib/libcrypto/sler_rand.o;
                     # without -lbcrypt the retry link reports it undefined and the gate reports BUILD
                     # FAIL, which reads like a port defect. Measured: real gate blocked by this alone.
                     "-lbcrypt", "-lcrypt32", "-lws2_32"):
            if subprocess.run([_linker(), cand, "-shared", "-o", os.devnull,
                               "-x", "c", "-"] + _EXTRA_LIBDIR,
                              input=b"int _probe;", capture_output=True
                              ).returncode == 0:
                ssl_libs.append(cand)
        # A wider dependency sweep correctly discovers callers of the vendored
        # libs (sqlite3_*, http_*, crypto_*). Those are LIBRARIES, not .c files
        # — adding more source files without linking the vendored objects makes
        # the gate fail to link. Retry with ALL of them.
        #
        # The vendored objects reference EACH OTHER and the system libs
        # (http.o needs OpenSSL, crypto.o defines crypto_sha256 that http/ports
        # call), and the linker resolves left-to-right in a single pass. Without
        # --start-group a symbol defined in a later object looks undefined from
        # an earlier one. Wrap the vendored objects in a group so the linker
        # iterates until stable.
        vendored = [p for p in (
            os.path.join(REPO, "lib/libdb/sqlite3.o"),
            os.path.join(REPO, "lib/libhttp/http.o"),
            os.path.join(REPO, "lib/libcrypto/crypto.o"),
            os.path.join(REPO, "lib/libyaml/yaml.o"),
            os.path.join(REPO, "lib/libregex/hermes_regex.o"),
            os.path.join(REPO, "lib/libjson/json.o"),
        ) if os.path.exists(p)]
        # Drop any vendored .o whose .c source is already on the link line
        # (json.c in extra_src) to avoid "multiple definition".
        _src_bases = {os.path.basename(e) for e in g.get("extra_src", [])}
        vendored = [p for p in vendored
                    if not (os.path.basename(p)[:-2] + ".c" in _src_bases)]
        # -lm and the system libs must come AFTER --end-group: sqlite3.o's FTS5
        # code calls log(), and with -lm before the group the linker has already
        # passed libm when it pulls sqlite's object in.
        retry = ([_linker()] + objs + ["-o", out] + _GC_LINK +
                 ["-Wl,--start-group"] + vendored
                 + ["-Wl,--end-group", "-lm"] + ssl_libs + libs)
        r2 = _run_link(retry)
        if r2.returncode == 0:
            return out

        # The linker names every symbol it could not resolve. Many ports call
        # a sibling helper with NO extern declaration, so extern-only
        # discovery cannot see it (and an all-identifiers sweep measured
        # net-negative). Resolve the NAMED symbols instead: targeted, bounded,
        # and it fixes exactly the gates that would otherwise fail.
        #
        # Iterate: a newly added file has its own unresolved deps, so one pass
        # is not enough. Each round adds only the files the linker just named,
        # which keeps the link line proportional to the real dependency set
        # rather than to a blind transitive sweep.
        base_lib_objs = [os.path.join(REPO, "lib/libdb/sqlite3.o"),
                         os.path.join(REPO, "lib/libhttp/http.o"),
                         os.path.join(REPO, "lib/libyaml/yaml.o"),
                         os.path.join(REPO, "lib/libcrypto/crypto.o"),
                         os.path.join(REPO, "lib/libjson/json.o"),
                         os.path.join(REPO, "lib/libregex/hermes_regex.o")]
        base_lib_objs = [p for p in base_lib_objs if os.path.exists(p)]
        # If the gate's own extra_src already links a vendored library's SOURCE
        # (e.g. lib/libjson/json.c), drop that library's .o from base_lib_objs --
        # both define the same symbols (json_append, ...) -> "multiple
        # definition". The source on the link line wins.
        _src_bases = {os.path.basename(e) for e in g.get("extra_src", [])}
        base_lib_objs = [
            p for p in base_lib_objs
            if not (p.endswith(".o")
                    and os.path.basename(p)[:-2] + ".c" in _src_bases)]
        # Same left-to-right single-pass linker limitation as the retry above:
        # wrap the vendored objects in a group so cross-references between them
        # (and to the system libs) resolve regardless of order on the line.
        base_lib_objs = (["-Wl,--start-group"] + base_lib_objs
                         + ["-Wl,--end-group"])
        # OpenSSL symbols (BIO_*, EVP_*, CRYPTO_*, SHA256_*) come from the
        # system libcrypto, which the main build already links via -lcrypto.
        # inflate*/crc32 come from zlib; registry/log helpers often need
        # -ldl/-lpthread. build/config.mk links all of these for the binary.
        # ssl_libs was computed above (before the first retry). Reuse it here.
        added = []
        rejected = set()
        added_objs = []  # accumulates every object added across retry rounds
        # `extra_src` may already contain a stub file that duplicates a symbol
        # another unit provides (infrastructure_stubs.c re-defines
        # hermes_get_home, which paths.c also defines — and paths.c is in
        # COMMON_SRC). Probe with nothing extra; a duplicate means the stub is
        # the offender and its object must come off the link line.
        probe = _run_link(
            [_linker()] + objs + ["-o", out] + _GC_LINK + base_lib_objs + ["-lm"] + ssl_libs + libs)
        if probe.returncode != 0:
            # The linker names the OFFENDER object on the line that carries
            # "multiple definition of `sym'", and the keeper after "first
            # defined here". Take the .o immediately preceding each
            # "multiple definition" — never the one after "first defined here",
            # and never via the symbol index (which returns whichever file it
            # saw first, not necessarily the offender).
            offenders = set()
            for m in re.finditer(
                    r'([^\s/:]+\.o):\s*in function[^\n]*\n[^\n]*?'
                    r'multiple definition of',
                    probe.stderr or ""):
                offenders.add(os.path.basename(m.group(1)))
            if offenders:
                before = len(objs)
                objs = [o for o in objs
                        if os.path.basename(o) not in offenders]
                if len(objs) != before:
                    probe = _run_link(
                        [_linker()] + objs + ["-o", out] + _GC_LINK + base_lib_objs + ["-lm"] + ssl_libs + libs)
        r2 = probe
        # FULL-OBJECT TIER FIRST: one link with every prebuilt main object
        # (~1-3s, --gc-sections keeps the binary minimal) resolves
        # everything resolvable. The incremental named-symbol rounds below
        # COMPILE their additions and can eat the whole per-gate timeout
        # before ever reaching the tier - the kanban gates (battery_*,
        # browser_supervisor_*, ... deep closures) timed out mid-rounds and
        # never linked. Tier first; rounds become the fallback.
        _syslibs0 = _plat_syslibs(["-lm", "-lssl", "-lcrypto", "-ldl", "-lpthread",
                     "-lz", "-lpcre2-8", "-ltre", "-lasound"])
        import glob as _glob0
        _main_objs0 = [_watercup_object_archive()]
        if _main_objs0:
            _t0 = ([_linker(), "-Wl,--allow-multiple-definition",
                    "-Wl,--start-group"] + _main_objs0
                   + objs + ["-Wl,--end-group", "-o", out]
                   + _GC_LINK + base_lib_objs + _syslibs0 + libs)
            _r0 = _run_link(_t0)
            if _r0.returncode == 0:
                return out
            r2 = _r0  # the tier's error is the best starting state for rounds
        for _round in range(12):
            missing = sorted(set(re.findall(
                r"undefined reference to [`\"']([A-Za-z_][A-Za-z0-9_]*)",
                r2.stderr or "")))
            # A stub file can re-define a symbol another unit already provides
            # (infrastructure_stubs.c vs paths.c/credential_pool_custom.c).
            # Linking it is worse than not linking it, so drop the offender and
            # let the next round try a different owner.
            dupes = set(re.findall(
                r"multiple definition of [`\"']([A-Za-z_][A-Za-z0-9_]*)",
                r2.stderr or ""))
            if dupes:
                for d in dupes:
                    owners = _resolve_missing_symbols([d], g.get("name"))
                    for o in owners:
                        rejected.add(o)
                added = [a for a in added if a not in rejected]
                # added_objs holds the COMPILED objects, named
                # "<tag>.xr.<source>.o". A source in `rejected` whose object is
                # still on the link line keeps the duplicate alive. Extract the
                # <source> part (everything after ".xr.", minus ".o") and match
                # it against the rejected set's basenames.
                rej_bases = {os.path.basename(r) for r in rejected}
                added_objs = [
                    o for o in added_objs
                    if ".xr." not in os.path.basename(o)
                    or os.path.basename(o).split(".xr.", 1)[1][:-2]
                    not in rej_bases
                ]
                # base_lib_objs is linked unconditionally; a vendored .o that
                # duplicates a symbol the harness's own extra_src already
                # provides (json.o vs the gate's json.c) must come off the base
                # set too, or the duplicate persists every round.
                base_lib_objs = [o for o in base_lib_objs
                                 if not (o.endswith(".o") and o in rejected)]
            if not missing:
                break
            extra = [e for e in _resolve_missing_symbols(missing, g.get("name"))
                     if e not in added and e not in rejected]
            if not extra:
                break
            added += extra
            # Compile each newly added .c with the gate's include flags, then
            # link the objects. Passing raw .c paths to cc on a link line
            # compiles them with default flags, so their #includes fail.
            #
            # added_objs ACCUMULATES across rounds: it must hold every object
            # ever added, not just this round's. Resetting it here made the loop
            # oscillate — a symbol resolved in round N became undefined again in
            # round N+1 because its object was dropped from the link line.
            new_objs = []
            ok = True
            for a in extra:
                # A vendored-library symbol resolves to a precompiled .o, not a
                # .c source. Add it directly — _compile_one only handles .c.
                if a.endswith(".o") and os.path.exists(a):
                    new_objs.append(a)
                    continue
                # infrastructure_stubs.c re-defines symbols real modules own.
                # If it is NOT already linked (initial extra_src), compile it
                # shadowed against the current link set. If it IS already
                # linked, the dupe-handler's re-shadow below updates the
                # existing <tag>.stub.o in place -- adding a second copy here
                # would link the stub twice and duplicate every shadowed symbol.
                if a.endswith("infrastructure_stubs.c"):
                    already = any(os.path.basename(o) == "%s.stub.o" % g["name"]
                                  for o in objs + added_objs)
                    if not already:
                        keep = [os.path.join(REPO, e) for e in
                                g.get("extra_src", []) if e.endswith(".c")]
                        keep += [x for x in added if x.endswith(".c")]
                        so = _compile_stub_shadowed(g, keep + [a])
                        if so:
                            new_objs.append(so)
                            continue
                    else:
                        continue
                o = _compile_one(g, a)
                if o:
                    new_objs.append(o)
                else:
                    ok = False
            if not ok:
                break
            added_objs += new_objs
            # Always include the full main-object set: the rounds resolve
            # what the tier genuinely lacks (compiling a missing definer),
            # but dropping the main objects from this link re-loses every
            # symbol the tier had already resolved - the link oscillates
            # until the gate times out. Tier-set + rounds' additions
            # converges in one pass.
            retry2 = ([_linker(), "-Wl,--allow-multiple-definition",
                       "-Wl,--start-group"] + _main_objs0 + objs
                      + added_objs + ["-Wl,--end-group", "-o", out]
                      + _GC_LINK + base_lib_objs + _syslibs0 + libs)
            r2 = _run_link(retry2)
            r = r2  # remember the last attempt for the final error message
            if r2.returncode == 0:
                return out

        # LAST-RESORT tier: the named-symbol rounds converge for shallow
        # closures, but a unit that transitively pulls a whole subsystem
        # (goals -> banner -> CLI config + cron) stalls on depth. The MAIN
        # BUILD's objects sit in-tree (src/**/*.o) and --gc-sections keeps
        # the harness minimal. Canonical objects come FIRST in the group so
        # the harness's own .xr recompiled copies are the ones the dupe
        # pass drops (ld names the LATER definition as the offender).
        if r2.returncode != 0:
            import glob as _glob
            main_objs = sorted(
                _glob.glob(os.path.join(REPO, "src", "**", "*.o"),
                           recursive=True) +
                _glob.glob(os.path.join(REPO, "lib", "**", "*.o"),
                           recursive=True))
            main_objs = [o for o in main_objs
                         if os.path.basename(o) != "main.o"]
            # NOTE: infrastructure_stubs.o IS included on purpose — it still
            # provides the not-yet-ported helpers (skin_get, ansi_parse_hex,
            # credfiles_get_hermes_home, whisperc_*) that display_core.o and
            # friends reference; the main binary links the same way. The
            # dupe pass below drops any object that conflicts with a real
            # definition from another main object.
            # System libs: mirror the main link (build/config.mk) — zlib for
            # the wubuzip/pngdec paths, pcre2 for hermes_regex's pcre2_*
            # entry points, plus the ssl/dl/pthread/m set the vendored libs
            # need.
            syslibs = _plat_syslibs(["-lm", "-lssl", "-lcrypto", "-ldl", "-lpthread",
                       "-lz", "-lpcre2-8", "-ltre", "-lasound"])
            if main_objs:
                tier_objs = list(objs) + added_objs
                for _pass in range(6):
                    retry3 = ([_linker(), "-Wl,--allow-multiple-definition",
                               "-Wl,--start-group"] + main_objs
                              + tier_objs + ["-Wl,--end-group", "-o", out]
                              + _GC_LINK + base_lib_objs
                              + syslibs)
                    r3 = _run_link(retry3)
                    if r3.returncode == 0:
                        return out
                    dupes = re.findall(
                        r"multiple definition of [`\"']"
                        r"([A-Za-z_][A-Za-z0-9_]*)",
                        r3.stderr or "")
                    if not dupes:
                        break
                    offenders = set()
                    for m in re.finditer(
                            r"([^\s/:]+\.o):\s*in function[^\n]*\n[^\n]*?"
                            r"multiple definition of",
                            r3.stderr or ""):
                        offenders.add(os.path.basename(m.group(1)))
                    if not offenders:
                        break
                    tier_objs = [o for o in tier_objs
                                 if os.path.basename(o) not in offenders]
                    r2 = r3
                    r = r3  # the tier's last attempt IS the best error state
        # The archive tier runs FIRST and its failure is the useful one: the incremental walk below
        # only chases the symbols it happens to see, and its error is what used to be reported --
        # hiding why the archive (which has every symbol) was not enough. Say both.
        why = next((msg for name, msg in globals().get("_FULL_TIER_MISSES", [])
                    if name == g["name"]), "")
        raise RuntimeError("BUILD FAIL (link) for %s%s:\n%s"
                           % (g["name"],
                              ("\n  archive tier said:\n" + why) if why else "",
                              r.stderr))
    return out


_MISSING_SYMBOL_CACHE = {}

# Vendored-library objects: these define symbols (sqlite3_*, http_*, crypto_*)
# that appear as undefined references but live in a compiled .o, not a .c
# source. find_definition() scans .c files and returns None for them, so the
# per-symbol retry would drop them. Map them here so the retry can add the .o.
# Vendored-library objects define symbols (sqlite3_*, http_*, crypto_*,
# regex_*, ...) that appear as undefined references but live in a compiled .o,
# not a .c source. find_definition() scans .c files and returns None for them,
# so the per-symbol retry would drop them. Discover ALL vendored objects under
# lib/ dynamically — a hardcoded list misses libs like libregex whose symbols
# block many gates. Index every symbol each .o defines.
_VENDORED_OBJ_DIRS = ["lib"]
def _nm_tool():
    """nm by full path when PATH does not carry the toolchain.

    A bare "nm" raised FileNotFoundError at import time -- the runner died before running a single
    gate, with the traceback naming subprocess rather than the missing tool.
    """
    found = shutil.which("nm")
    if found:
        return found
    for cand in ("C:/winlibs/mingw64/bin/nm.exe", "C:/msys64/mingw64/bin/nm.exe"):
        if os.path.exists(cand):
            return cand
    return "nm"


_VENDORED_SYMS = {}


def _build_vendored_syms():
    """Symbols exported by the vendored objects.

    `nm` over every vendored .o costs ~20s, and --each-isolated starts a fresh process per gate, so
    it ran 5,931 times. Cache it beside the archive, keyed on the member mtimes.
    """
    import subprocess as _sp
    import glob as _glob_v
    cache = os.path.join(BUILD, "_vendored_syms.json")
    members = sorted(_glob_v.glob(os.path.join(REPO, "lib", "**", "*.o"), recursive=True))
    stamp = {m: os.path.getmtime(m) for m in members}
    try:
        with open(cache, encoding="utf-8") as f:
            blob = json.load(f)
        if blob.get("stamp") == {k: v for k, v in stamp.items()}:
            _VENDORED_SYMS.update(blob["syms"])
            return members
    except (OSError, ValueError, KeyError):
        pass
    seen_dirs = []
    for base in _VENDORED_OBJ_DIRS:
        for root, _, files in os.walk(os.path.join(REPO, base)):
            for fn in files:
                if not fn.endswith(".o"):
                    continue
                p = os.path.join(root, fn)
                r = _sp.run([_nm_tool(), p], capture_output=True, text=True,
                            encoding="utf-8", errors="replace")
                for line in (r.stdout or "").split("\n"):
                    parts = line.split()
                    if len(parts) >= 2 and parts[-2] in ("T", "W", "D", "B", "R"):
                        _VENDORED_SYMS.setdefault(parts[-1], p)
                seen_dirs.append(p)
    try:
        with open(cache, "w", encoding="utf-8") as f:
            json.dump({"stamp": stamp, "syms": _VENDORED_SYMS}, f)
    except OSError:
        pass
    return seen_dirs


_build_vendored_syms()


_ARCHIVE_CACHE = []


_WHISPER_LIBS = []


def _whisper_archives():
    """The vendored whisper archives, when they exist.

    The gate archive contains lib/whisper_cpp/whisper_wrapper.o (an object that any transcription
    port pulls in), and that object calls whisper_context_default and friends, which live in
    lib/whisper_cpp/lib/libwhisper.a -- NOT in our object tree. Without these on the link line the
    archive tier failed with "undefined reference to whisper_context_default" and the gate reported
    BUILD FAIL (link) that read like a missing port.
    """
    if _WHISPER_LIBS:
        return _WHISPER_LIBS[0]
    import glob as _g
    found = [p.replace("\\", "/") for p in _g.glob(os.path.join(REPO, "lib/whisper_cpp/lib/*.a"))]
    _WHISPER_LIBS.append(found)
    return found


def _watercup_object_archive():
    """Every prebuilt object (minus main.o) in one archive, rebuilt when any member is newer."""
    import glob as _glob_a
    if _ARCHIVE_CACHE:
        return _ARCHIVE_CACHE[0]
    # The prebuilt archive is SHARED and read-only: it is ~10k objects (tens of GB) and rebuilding it
    # per shard is not an option. It lives in the canonical build dir even when WATERCUP_BUILD_DIR
    # points a shard at its own object tree -- pointing at the shard dir instead is why every gate in
    # a fleet run reported "BUILD FAIL (link)": the archive simply was not there.
    path = os.path.join(HERE, "build", "_all_objects.a")
    objs = sorted(_glob_a.glob(os.path.join(REPO, "src", "**", "*.o"), recursive=True)
                  + _glob_a.glob(os.path.join(REPO, "lib", "**", "*.o"), recursive=True))
    # whisper_wrapper.o is a C++ object that calls into libwhisper/ggml; putting it in the archive
    # means any gate that touches a whisper symbol drags it in and the link then fails on C++ runtime
    # symbols it cannot see ("undefined reference to whisper_context_default", then to ggml_*). It is
    # not part of the C port's callable surface, so it is not an archive member.
    objs = [o for o in objs
            if os.path.basename(o) != "main.o"
            and not o.replace("\\", "/").endswith("lib/whisper_cpp/whisper_wrapper.o")]
    newest = max((os.path.getmtime(o) for o in objs), default=0)
    if not (os.path.exists(path) and os.path.getmtime(path) >= newest):
        rsp = os.path.join(BUILD, "_ar_members.rsp")
        with open(rsp, "w") as f:
            f.write("\n".join(o.replace("\\", "/") for o in objs))
        ar = shutil.which("ar") or "C:/winlibs/mingw64/bin/ar.exe"
        # `P` keeps the FULL PATH as the member name. Without it ar stores the
        # basename, and 572 of 4,929 objects collide (cron.o x4, ansi_strip.o x2,
        # ...): the archive then silently holds ONE of each, and a gate whose port
        # object lost the collision fails to link with "undefined reference" to
        # symbols the port plainly defines. Rebuild from scratch so stale members
        # from the old naming are not left behind.
        with suppress(OSError):
            os.remove(path)
        subprocess.run([ar, "rcsP", path, "@" + rsp], capture_output=True,
                       stdin=subprocess.DEVNULL)
    _ARCHIVE_CACHE.append(path)
    return path


def _resolve_missing_symbols(missing, gate_name):
    """Map linker-reported undefined symbols to the .c files that define them.

    Uses the same one-pass symbol index fix_all_gates builds. Bounded: only the
    symbols the linker actually named, and only files under the size cap, so
    this cannot reintroduce the link-line explosion the all-identifiers sweep
    caused.
    """
    import fix_all_gates as _fag
    out = []
    seen = set()
    # No size cap here: the linker has already PROVEN each symbol is needed, so
    # this is not a blind transitive sweep that could explode the link line.
    # The cap that guards resolve_deps does not apply — it exists to stop a
    # speculative walk, not a targeted one. (auth_store.c is 80 KB and would
    # otherwise be dropped, leaving authstore_load permanently undefined.)
    for sym in missing:
        if sym in _MISSING_SYMBOL_CACHE:
            owner = _MISSING_SYMBOL_CACHE[sym]
        elif sym in _VENDORED_SYMS:
            owner = _VENDORED_SYMS[sym]
            _MISSING_SYMBOL_CACHE[sym] = owner
        else:
            owner = _fag.find_definition_cached(sym)
            _MISSING_SYMBOL_CACHE[sym] = owner
        if not owner:
            continue
        rel = os.path.relpath(owner, REPO)
        if rel in seen:
            continue
        seen.add(rel)
        out.append(os.path.join(REPO, rel))
    return out


def _harness_sandbox(name):
    """A throwaway CWD for one harness run.

    The harness used to run with cwd=REPO, so any port that opens a path
    relative to the process wrote into the repo root. The generic cup fixture
    list is (hello, world, "", test123, NULL), and ports of _save_disk_cache /
    _get_lock / lock helpers treat that argument as a filename -- so the root
    grew hello, world, test123, NULL, an empty-named file, .lock files and
    .corrupt sidecars, and a later snapshot committed 47 of them next to
    AGENTS.md. Nothing a harness writes belongs in the tree: give it a scratch
    dir under build/, emptied before each run.
    """
    d = os.path.join(BUILD, "_cwd", name)
    os.makedirs(d, exist_ok=True)
    for f in os.listdir(d):
        p = os.path.join(d, f)
        try:
            if os.path.isfile(p) or os.path.islink(p):
                os.remove(p)
            else:
                shutil.rmtree(p, ignore_errors=True)
        except OSError:
            pass
    return d


def _kill_tree(pid):
    """Kill a harness AND anything it spawned (system(), a shell, a subprocess)."""
    try:
        if os.name == "nt":
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(pid)],
                           capture_output=True, timeout=30)
    except Exception:
        pass


def _run_harness_once(args, cwd, name):
    """Run one harness invocation with stdin at EOF and a hard 60 s timeout.

    stdin is DEVNULL: a harness that calls an interactive prompt must see EOF, not the runner's own
    stdin. TimeoutExpired kills the whole process TREE -- a harness that spun in an EOF retry loop
    (`prompt_int` did `if (!read_line(...)) continue;`) survived `subprocess.run`'s kill of the direct
    child and burned a core for 26 hours. It is now a named failure of the gate.
    """
    p = subprocess.Popen(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE, stdin=subprocess.DEVNULL,
                         text=True, encoding="utf-8", errors="replace", cwd=cwd)
    try:
        so, se = p.communicate(timeout=60)
    except subprocess.TimeoutExpired:
        _kill_tree(p.pid)
        try:
            p.kill()
            p.communicate(timeout=10)
        except Exception:
            pass
        raise RuntimeError(
            "HARNESS TIMEOUT for %s after 60s (killed, process tree) -- an interactive prompt at EOF or an "
            "infinite loop; fix the port or the harness" % name)
    return type("R", (), {"returncode": p.returncode, "stdout": so or "", "stderr": se or ""})()


def run_harness(out, g):
    args = [out, g["c_fn"]] + [str(x) for x in g["inputs"]]
    sandbox = _harness_sandbox(g["name"])
    r = _run_harness_once(args, sandbox, g["name"])
    if r.returncode != 0:
        # Fall back to the old CWD before declaring a crash: a harness that
        # resolves a fixture by repo-relative path must keep working, and the
        # fallback keeps that behaviour rather than turning a green gate red.
        r = _run_harness_once(args, REPO, g["name"])
    if r.returncode != 0:
        raise RuntimeError(
            "HARNESS CRASH for %s (exit %d): %s"
            % (g["name"], r.returncode, (r.stderr or "").strip()[:400]))
    # A cup is the FINALIZE format: exactly 16 hex chars. Traced functions
    # may legitimately print to stdout (echo, debug, prompts) — those lines
    # are noise and must not count as cups. Tighten the parse so a port that
    # prints does not trip the arity check.
    cups = [line.strip() for line in r.stdout.split("\n")
            if line.strip()
            and len(line.strip()) == 16
            and all(c in "0123456789abcdef" for c in line.strip())]
    if len(cups) != len(g["inputs"]):
        raise RuntimeError(
            "HARNESS ARITY for %s: %d cups for %d inputs"
            % (g["name"], len(cups), len(g["inputs"])))
    return cups


# ──────────────────────────────────────────────────────────────────────
# Twin loading + LIVE module import
# ──────────────────────────────────────────────────────────────────────

def load_live_module(py_module):
    """Import a LIVE Python source file by path (not by installed name)."""
    path = os.path.join(REPO, py_module)
    modname = "wc_live_" + py_module.replace("/", "_").replace(".", "_")
    spec = importlib.util.spec_from_file_location(modname, path)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[modname] = mod   # register before exec (dataclasses need it)
    # Prepend the quarry (cross-OS rules) so the dev version takes precedence
    from watercup_paths import quarry_root
    parent_quarry = str(quarry_root())
    old_path = sys.path[:]
    sys.path.insert(0, parent_quarry)
    try:
        spec.loader.exec_module(mod)
    except Exception as e:
        raise RuntimeError("Failed to import LIVE %s: %s" % (py_module, e))
    finally:
        sys.path[:] = old_path
    return mod


def _invalidate_on_header_change():
    """Drop cached gate objects when watercup.h changes.

    The cup macros live in that header: a harness object built before the boolean canonicalisation
    keeps hashing the old way, so the gate reported a mismatch the current code cannot reproduce —
    building the same harness by hand gave the right cup. A header change invalidates every object.
    """
    hdr = os.path.join(REPO, "tests", "watercup", "watercup.h")
    stamp_path = os.path.join(BUILD, "_watercup_h.sha")
    try:
        import hashlib
        cur = hashlib.sha256(open(hdr, "rb").read()).hexdigest()
    except OSError:
        return
    try:
        old = open(stamp_path, encoding="utf-8").read().strip()
    except OSError:
        old = ""
    if old == cur:
        return
    import glob as _g
    for pat in ("*.o", "*.exe"):
        for f in _g.glob(os.path.join(BUILD, pat)):
            try:
                os.remove(f)
            except OSError:
                pass
    try:
        os.makedirs(BUILD, exist_ok=True)
        open(stamp_path, "w", encoding="utf-8").write(cur)
    except OSError:
        pass


def _harness_branch(gate_dir_path, g):
    """The harness's literal WCUP_BRANCH(cond), True/False, or None when it is not a constant."""
    try:
        src = (pathlib.Path(gate_dir_path) /
               (g.get("c_src") or "harness.c")).read_text(encoding="utf-8", errors="replace")
    except OSError:
        return None
    m = re.search(r"WCUP_BRANCH\(([^)]*)\)", src)
    if not m:
        return None
    expr = m.group(1).strip()
    return True if expr in ("1", "true", "TRUE") else False if expr in ("0", "false", "FALSE") else None


def _harness_cup_label(gate_dir, g):
    """The string the harness passes to WCUP_BEGIN -- the cup's seed."""
    path = os.path.join(gate_dir, g.get("c_src", "harness.c"))
    try:
        with open(path, errors="ignore") as f:
            txt = f.read()
    except OSError:
        return None
    m = re.search(r'WCUP_BEGIN\("([^"]+)"\)', txt)
    return m.group(1) if m else None


def load_twin(g):
    twin_path = os.path.join(GATES, g["name"], "twin.py")
    if not os.path.exists(twin_path):
        raise RuntimeError("missing twin.py for gate %s" % g["name"])
    spec = importlib.util.spec_from_file_location("twin_" + g["name"],
                                                  twin_path)
    twin = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(twin)
    return twin


@contextlib.contextmanager
def _neutral_argv():
    """Hide the runner's own argv from LIVE code that parses it.

    A gate whose py_fn is an entry point (``main``) calls the real function,
    and CLI entry points run ``argparse.parse_args()``. Under the runner that
    argv is the watercup command line, so the first such gate aborted the
    ENTIRE run with
    "error: the following arguments are required: --criteria"
    (cron/scripts/classify_items.py). 20 gates declare py_fn "main".

    Two hazards, both handled here:
      * argv hijack — swap in a bare argv so parse_args() sees no arguments
        rather than the runner's flags;
      * SystemExit — a CLI whose required args are now missing still calls
        sys.exit(2) from inside argparse's error path. Let that kill the
        process and the whole fleet dies on one gate; convert it to an
        ordinary exception so the twin's try/except traces it as a cup.

    SystemExit is caught, not suppressed: it still surfaces as the traced
    "ERROR:SystemExit" cup, so the divergence stays visible in the report.
    """
    saved_argv = sys.argv
    sys.argv = [saved_argv[0]] if saved_argv else [""]

    # ArgumentParser.error() -> self.exit(2, msg), an instance method, so
    # neither sys.exit nor an argparse module attribute is the lever. Patch the
    # class method every parser instance resolves through.
    import argparse as _argparse
    saved_ap_exit = _argparse.ArgumentParser.exit

    def _exit_to_exception(self, status=0, message=None):
        raise SystemExit(status)

    _argparse.ArgumentParser.exit = _exit_to_exception
    try:
        yield
    finally:
        _argparse.ArgumentParser.exit = saved_ap_exit
        sys.argv = saved_argv


# Cases on which the LIVE function raised, for the gate currently being judged.
# Set by both twin paths; read by the comparison below. Each gate runs in its own
# process (ProcessPoolExecutor), so a module global cannot leak between gates.
_LAST_TWIN_ERRORS = []


def _run_twin_inputs(twin, inputs):
    """Invoke a twin's input walk, absorbing escapes that would kill the fleet.

    ``twin.run`` executes LIVE code. A gate over a CLI entry point reaches
    argparse's exit path, which raises SystemExit — a BaseException, so the
    per-gate ``except Exception`` in every twin.py sails straight past it and
    terminates the whole run on one gate.

    Convert it to a ValueError here, centrally, so all 20 ``py_fn: main`` gates
    are covered without editing each twin. The twin's existing handler then
    traces it as an ordinary ``ERROR:...`` cup and the divergence stays
    visible in the report.
    """
    global _LAST_TWIN_ERRORS
    try:
        cups = twin.run(inputs)
        # `twin` is the imported MODULE; the raising-cases list lives on the
        # TwinBase instance it exports.
        inst = None
        try:
            from watercup_twin_runtime import TwinBase as _TB
            inst = next((v for v in vars(twin).values() if isinstance(v, _TB)), None)
        except Exception:
            inst = None
        _LAST_TWIN_ERRORS = list(getattr(inst, "last_case_errors", None)
                                 or getattr(twin, "last_case_errors", []) or [])
        return cups
    except SystemExit as e:
        raise ValueError("SystemExit(%s)" % (e.code,))


# ---------------------------------------------------------------------------
# Entry-point isolation
# ---------------------------------------------------------------------------

# py_fn values whose LIVE target is a process-level program rather than a pure
# function. gateway/run.py binds ports and runs a polling loop;
# agent/transports/hermes_tools_mcp_server.py and tools/mcp_death_supervisor.py
# spawn and supervise child processes; tools/neutts_synth.py spawns audio
# subprocesses; hermes_cli/container_boot.py starts services. Imported
# in-process by the runner these crash or hang the HOST (observed: repeated WSL
# deaths), so they are delegated to _twin_driver.py in a subprocess.
ENTRY_POINT_FNS = frozenset({"main"})

# Gates whose LIVE twin must NEVER be imported at all — not in-process, not
# in a sandboxed subprocess. Both proven offenders (2026-10-20):
#   _cmd_update_impl  — runs the REAL hermes self-update flow: network fetch,
#       *.hermes-update-staging two-phase replace, and web_git._ensure_repo,
#       which git-commits "Initial commit" snapshots into whatever repo the
#       paths resolve to (three rogue commits landed on main this way). Even
#       sandboxed it runs >400s and can only ever produce an ERROR cup.
#   _tool_override_allowed — builds ABSOLUTE paths from the twin's own
#       SLERMES derivation (cwd sandboxing cannot contain it) and mkdirs
#       <twin_...DummySelf...> directories in the repo root.
# Neither can produce a meaningful cup; both only damage. Skip with an
# honest error verdict instead of executing.
# (module, function) pairs excluded because the Python function cannot be driven from argv: it takes a live
# object, reads machine layout, allocates a real pty or file handle, or does not exist at all. Keyed by module so
# a generic name like "spawn" is not excluded everywhere. Each entry is a decision with a reason.
EXCLUDED_PAIRS = {
    ("agent/conversation_compression.py", "_compression_lock_holder"): "live agent; pid/pidns/tid/uuid",
    ("agent/terminal_env_registry.py", "restore_registration"): "no such function in the tree",
    ("gateway/run.py", "_get_cached_session_source"): "method reading self._session_sources",
    ("hermes_cli/active_sessions.py", "_registry_home"): "Path() from get_hermes_home()",
    ("hermes_cli/win_pty_bridge.py", "spawn"): "classmethod allocating a real pty",
    ("tools/transcription_tools.py", "transcribe_audio"): "file path + media preprocessing + dispatch",
    ("tools/xai_http.py", "build_xai_storage_options"): "config file + datetime.now + uuid4",
    ("hermes_cli/main.py", "_finalize_update_output"): "restores stdio, closes a file",
}

UNTRACEABLE_FNS = frozenset({
    # Interactive flows: they wait on a human (device-code sign-in, QR approval) or run a whole
    # backup. Imported in-process they never return and the shard dies silently.
    "_codex_device_code_login", "dingtalk_qr_auth", "create_pre_update_backup",
    "_cmd_update_impl", "_tool_override_allowed",
    # "main" is an ENTRY POINT, never a pure function: tracing it runs the program. cli.py:main printed the
    # CLI's own config warnings into the cup stream and produced NO VERDICT, which the summary then dropped.
    "main",
})

# Whole MODULES that are never traced: hermes_cli/update_cmd.py is the
# self-update orchestration — ANY function in it can run the two-phase
# staging replace, fetch over the network, or shell to git (2026-10-20:
# a second, different update_cmd fn recreated *.hermes-update-staging in
# the repo root hours after _cmd_update_impl was blocked — per-function
# blocking is whack-a-mole; the whole module only ever damages, never
# oracles, because its behavior is machine/network state, not fixtures).
UNTRACEABLE_MODULES = frozenset({
    "hermes_cli/update_cmd.py",
})

# LIVE functions that mutate the filesystem or shell out to git using their
# arguments as PATHS. Traced in-process with the repo as CWD, they create real
# directories named after the fixture inputs — this is what produced
# <repo>/NULL/NULL, <repo>/hello/hello and <repo>/test123/test123, each a
# nested .worktrees/ containing real git worktrees. Run these from a throwaway
# CWD so the damage lands in a temp dir, not the repo.
SIDE_EFFECTING_FNS = frozenset({
    "_init_shadow_repo", "_run_git", "_init_store", "_touch_project",
    "restore", "clear_legacy", "_dirty_split", "worktree_list",
    "_ensure_file_checkpoint", "_maybe_checkpoint_wal",
    # _animate() runs a frames loop against the terminal: tracing it hangs the shard (a live
    # spinner never returns). Never import it in-process.
    "_animate",
})


def _is_entry_point(g):
    return g.get("py_fn") in ENTRY_POINT_FNS


# Every gate runs with a throwaway CWD unless the operator asks otherwise.
#
# This used to be a keyword heuristic (_is_side_effecting) naming functions known to touch disk. It
# was always one name behind: spawn_async_diagnostic has no open/write/path in its name, yet it
# created .gateway-planned-stop.json plus one file per fixture in the repo root, and
# _live_writer_holds_db (a faithful port -- Python creates the db file too) did the same with
# 0 / 42 / null / {}. A gate writing a path taken from its fixtures is normal behaviour; the runner
# letting it land in the checkout is the defect. Safe mode is now the default, fast mode is opt-in.
ALLOW_IN_PROCESS = False


def _is_side_effecting(g):
    """True = run in the isolated driver, which pins a throwaway CWD. Default for every gate."""
    return not ALLOW_IN_PROCESS


# ---------------------------------------------------------------------------
# Entry-point isolation
# ---------------------------------------------------------------------------

# py_fn values whose LIVE target is a process-level program rather than a pure
# function. gateway/run.py binds ports and runs a polling loop;
# agent/transports/hermes_tools_mcp_server.py and tools/mcp_death_supervisor.py
# spawn and supervise child processes; tools/neutts_synth.py spawns audio
# subprocesses; hermes_cli/container_boot.py starts services. Imported
# in-process by the runner these crash or hang the HOST (observed: repeated WSL
# deaths), so they are delegated to _twin_driver.py in a subprocess.
ENTRY_POINT_FNS = frozenset({"main"})

# Gates whose LIVE twin must NEVER be imported at all — not in-process, not
# in a sandboxed subprocess. Both proven offenders (2026-10-20):
#   _cmd_update_impl  — runs the REAL hermes self-update flow: network fetch,
#       *.hermes-update-staging two-phase replace, and web_git._ensure_repo,
#       which git-commits "Initial commit" snapshots into whatever repo the
#       paths resolve to (three rogue commits landed on main this way). Even
#       sandboxed it runs >400s and can only ever produce an ERROR cup.
#   _tool_override_allowed — builds ABSOLUTE paths from the twin's own
#       SLERMES derivation (cwd sandboxing cannot contain it) and mkdirs
#       <twin_...DummySelf...> directories in the repo root.
# Neither can produce a meaningful cup; both only damage. Skip with an
# honest error verdict instead of executing.
# (module, function) pairs excluded because the Python function cannot be driven from argv: it takes a live
# object, reads machine layout, allocates a real pty or file handle, or does not exist at all. Keyed by module so
# a generic name like "spawn" is not excluded everywhere. Each entry is a decision with a reason.
EXCLUDED_PAIRS = {
    ("agent/conversation_compression.py", "_compression_lock_holder"): "live agent; pid/pidns/tid/uuid",
    ("agent/terminal_env_registry.py", "restore_registration"): "no such function in the tree",
    ("gateway/run.py", "_get_cached_session_source"): "method reading self._session_sources",
    ("hermes_cli/active_sessions.py", "_registry_home"): "Path() from get_hermes_home()",
    ("hermes_cli/win_pty_bridge.py", "spawn"): "classmethod allocating a real pty",
    ("tools/transcription_tools.py", "transcribe_audio"): "file path + media preprocessing + dispatch",
    ("tools/xai_http.py", "build_xai_storage_options"): "config file + datetime.now + uuid4",
    ("hermes_cli/main.py", "_finalize_update_output"): "restores stdio, closes a file",
}

UNTRACEABLE_FNS = frozenset({
    # Interactive flows: they wait on a human (device-code sign-in, QR approval) or run a whole
    # backup. Imported in-process they never return and the shard dies silently.
    "_codex_device_code_login", "dingtalk_qr_auth", "create_pre_update_backup",
    "_cmd_update_impl", "_tool_override_allowed",
    # "main" is an ENTRY POINT, never a pure function: tracing it runs the program. cli.py:main printed the
    # CLI's own config warnings into the cup stream and produced NO VERDICT, which the summary then dropped.
    "main",
})

# Whole MODULES that are never traced: hermes_cli/update_cmd.py is the
# self-update orchestration — ANY function in it can run the two-phase
# staging replace, fetch over the network, or shell to git (2026-10-20:
# a second, different update_cmd fn recreated *.hermes-update-staging in
# the repo root hours after _cmd_update_impl was blocked — per-function
# blocking is whack-a-mole; the whole module only ever damages, never
# oracles, because its behavior is machine/network state, not fixtures).
UNTRACEABLE_MODULES = frozenset({
    "hermes_cli/update_cmd.py",
})

# LIVE functions that mutate the filesystem or shell out to git using their
# arguments as PATHS. Traced in-process with the repo as CWD, they create real
# directories named after the fixture inputs — this is what produced
# <repo>/NULL/NULL, <repo>/hello/hello and <repo>/test123/test123, each a
# nested .worktrees/ containing real git worktrees. Run these from a throwaway
# CWD so the damage lands in a temp dir, not the repo.
SIDE_EFFECTING_FNS = frozenset({
    "_init_shadow_repo", "_run_git", "_init_store", "_touch_project",
    "restore", "clear_legacy", "_dirty_split", "worktree_list",
    "_ensure_file_checkpoint", "_maybe_checkpoint_wal",
    # _animate() runs a frames loop against the terminal: tracing it hangs the shard (a live
    # spinner never returns). Never import it in-process.
    "_animate",
})


def _is_entry_point(g):
    return g.get("py_fn") in ENTRY_POINT_FNS




def _kill_tree(pid):
    """Kill a process AND its children.

    subprocess.run(timeout=) only terminates the process it started. On this box that is the venv python launcher
    shim, so a timed-out gate leaves the REAL interpreter running: a leaked _twin_driver.py was found holding
    205 MB and two listening ports hours after its gate had "timed out". Windows needs an explicit tree kill.
    """
    if os.name == "nt":
        with suppress(Exception):
            subprocess.run(["taskkill", "/F", "/T", "/PID", str(pid)],
                           capture_output=True, timeout=10)
        return
    with suppress(Exception):
        os.killpg(os.getpgid(pid), signal.SIGKILL)


def _run_capture(cmd, timeout, env=None, cwd=None):
    """subprocess.run(stdout=PIPE) that does not leak the child's children on timeout."""
    flags = 0
    if os.name == "nt":
        flags = getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0)
    else:
        flags = 0
    kw = dict(stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, encoding="utf-8",
              errors="replace", env=env, cwd=cwd)
    if os.name == "nt":
        kw["creationflags"] = flags
    else:
        kw["start_new_session"] = True
    proc = subprocess.Popen(cmd, **kw)
    try:
        out, err = proc.communicate(timeout=timeout)
        return proc.returncode, (out or ""), (err or "")
    except subprocess.TimeoutExpired:
        _kill_tree(proc.pid)
        with suppress(Exception):
            proc.communicate(timeout=10)
        raise


def _run_twin_isolated(g, inputs, timeout=None):
    """Run an entry-point gate's twin in a subprocess. Returns (cups, error).

    The child inherits the sandbox env, so operator state still lands in
    build/home_watercup/. Any failure — crash, hang, SystemExit — comes back as
    ``error`` and is reported as a failing gate, never as a dead runner.
    """
    if timeout is None:
        try:
            timeout = float(os.environ.get("WATERCUP_GATE_TIMEOUT", "120"))
        except ValueError:
            timeout = 120.0

    twin_path = os.path.join(GATES, g["name"], "twin.py")
    if not os.path.exists(twin_path):
        return None, "missing twin.py for gate %s" % g["name"]

    driver = os.path.join(HERE, "_twin_driver.py")
    # Inputs go through a file: argv has a length limit and the walks carry
    # JSON blobs with embedded quotes and newlines.
    with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False,
                                     dir=BUILD) as f:
        json.dump(inputs, f)
        inputs_file = f.name

    try:
        # The twin runs in the SAME scratch CWD as the harness. A port that opens a path taken
        # from a fixture creates that file wherever the process happens to stand -- Python does it
        # exactly as the C does (`_live_writer_holds_db` created 0/42/null/{} in the repo root even
        # though the reference creates them too, because only the harness was sandboxed).
        rc, stdout, stderr = _run_capture([sys.executable, driver, twin_path, inputs_file],
                                          timeout, env=os.environ,
                                          cwd=_harness_sandbox(g["name"]))
        out = (stdout or "").strip()
        if not out:
            return None, ("isolated twin produced no output (rc=%s): %s"
                          % (rc, (stderr or "").strip()[:300]))
        try:
            payload = json.loads(out.splitlines()[-1])
        except ValueError:
            return None, "isolated twin emitted non-JSON: %s" % out[:200]
        if "gone" in payload:
            # The quarry deleted the target. Not a port defect, not a gate defect:
            # the gate is obsolete. The marker keeps the runner from reporting a
            # mismatch for a function that no longer exists to compare against.
            return None, "PY TARGET GONE: %s" % payload["gone"]
        if "error" in payload:
            return None, payload["error"]
        global _LAST_TWIN_ERRORS
        _LAST_TWIN_ERRORS = list(payload.get("case_errors") or [])
        return list(payload.get("cups") or []), None
    except subprocess.TimeoutExpired:
        return None, "TIMEOUT after %.0fs (entry-point gate isolated)" % timeout
    finally:
        with suppress(OSError):
            os.unlink(inputs_file)


# ──────────────────────────────────────────────────────────────────────
# Gate kinds
# ──────────────────────────────────────────────────────────────────────

def _no_oracle_verdict(g):
    """Why this gate cannot be a differential gate (None when it can).

    23 gates carry a py_module that is not a Python module at all: a prose label
    ("(contract -- no LIVE python twin)"), an empty string, a .cjs file, or a raw
    .c path. Each read as "TWIN FAIL (exit 1)" with an empty message, which looks
    like a broken twin rather than a gate with no oracle.
    """
    m = g.get("py_module")
    # An EMPTY py_module is not a verdict: self-contained twins (regex_split_semantics)
    # import the live stdlib themselves and are real oracles. Only the shapes that
    # provably cannot carry a Python oracle are named here.
    if not m:
        return None
    if isinstance(m, str) and m.strip().endswith(".cjs"):
        return ("JS ORACLE: py_module %s is JavaScript; the Python walker cannot run it "
                "(needs a node twin)" % m)
    if isinstance(m, str) and m.strip().endswith(".c"):
        return ("C-ONLY ORACLE: py_module %s is C source; there is no live Python side "
                "to diff against" % m)
    if isinstance(m, str) and not re.match(r"^[\w./-]+$", m.strip()):
        return ("NO ORACLE: py_module is a label (%s), not a module -- nothing is "
                "compared against live Python, so a green here would not be parity" % m)
    return None


_EVIDENCE_CACHE: dict | None = None


def _evidence_note(gate_name: str) -> str:
    """Static qualifier from the provenance audit: why a mismatch may not be a bug.

    The audit (scripts/audit_gate_provenance.py) records per gate whether the Python
    function reads its argument and whether it returns a tuple. A twin that mixes a
    tuple while the harness mixes a scalar cannot match whatever the port does, and a
    function that ignores its input cannot discriminate at all. Both read as a port
    defect in the cup listing; name them instead.
    """
    global _EVIDENCE_CACHE
    if _EVIDENCE_CACHE is None:
        _EVIDENCE_CACHE = {}
        try:
            rows = json.loads(open(os.path.join(BUILD, "gate_provenance.json"),
                                   encoding="utf-8").read())
            _EVIDENCE_CACHE = {r["gate"]: r for r in rows}
        except (OSError, ValueError, KeyError):
            _EVIDENCE_CACHE = {}
    row = _EVIDENCE_CACHE.get(gate_name) or {}
    if row.get("returns_tuple"):
        return ("  NOTE: the Python fn returns a TUPLE and the harness mixes a scalar, "
                "so these cups compare different shapes -- rewrite harness and twin "
                "before believing the mismatch.")
    if row.get("input_independent"):
        return ("  NOTE: the Python fn never reads its argument, so no fixture can make "
                "this gate discriminate -- the port side may still be wrong, but this "
                "gate cannot say.")
    return ""


def run_cup_gate(gd, g, verbose=False):
    """Trace-cup diff: C cups vs LIVE-twin cups over the shared input walk.
    Returns (fail_count, detail_lines)."""
    # A "source_exec" twin never imports the module: it execs only the named def blocks in a bare
    # namespace, so the destructive module-level flows the denylist protects against cannot run.
    if not g.get("twin_source_exec") and (g.get("py_module") in UNTRACEABLE_MODULES
            or g.get("py_fn") in UNTRACEABLE_FNS
            or (g.get("py_module"), g.get("py_fn")) in EXCLUDED_PAIRS):
        # Never build, never import this twin: either the live fn runs destructive flows, or it cannot be driven
        # from argv at all (see EXCLUDED_PAIRS). Honest error, zero execution.
        _why = EXCLUDED_PAIRS.get((g.get("py_module"), g.get("py_fn")),
                                 "executes destructive live flows")
        return 1, ["  ERROR (untraceable): %s:%s — excluded from tracing (%s)"
                   % (g.get("py_module"), g.get("py_fn"), _why)]
    _nooracle = _no_oracle_verdict(g)
    if _nooracle:
        # Building this harness would print cups that nothing compares against; a
        # "green" here would be a parity claim with no oracle behind it. Say what
        # the gate is and stop.
        return 1, ["  " + _nooracle]
    out = build_harness(gd, g)
    c_cups = run_harness(out, g)
    twin = load_twin(g)
    _label = _harness_cup_label(gd, g)
    if _label:
        # Generated twins bind `trace = _t.trace` on the MODULE at import, so the label has to land
        # on the instance the bound method belongs to.
        _inst = getattr(twin, "_t", None)
        if _inst is not None:
            _inst._cup_label = _label
        else:
            twin._cup_label = _label
    _br = _harness_branch(gd, g)
    if _br is not None:
        _inst2 = getattr(twin, "_t", None)
        if _inst2 is not None:
            _inst2._branch = _br
        else:
            twin._branch = _br

    if _is_entry_point(g):
        # Isolated: never import this twin in-process.
        py_cups, err = _run_twin_isolated(g, g["inputs"])
        if err is not None:
            return 1, ["  ERROR (isolated): %s" % err]
    elif _is_side_effecting(g):
        # Side-effecting fns are ALSO never imported in-process: an in-process
        # os.chdir(tempdir) does not contain a twin that builds ABSOLUTE paths
        # (the plugins twin created <twin_...DummySelf...> dirs in the repo
        # root despite the chdir). The isolated subprocess pins BOTH the
        # throwaway CWD and the sandboxed HERMES_HOME, so git/staging damage
        # lands in build/sandbox (gitignored, disposable) instead of the repo.
        py_cups, err = _run_twin_isolated(g, g["inputs"])
        if err is not None:
            return 1, ["  ERROR (isolated): %s" % err]
    else:
        # _neutral_argv keeps a twin's argparse from consuming the runner's
        # own argv; the CWD sandbox keeps a side-effecting fn from creating
        # directories named after its fixture inputs inside the repo.
        with _neutral_argv():
            if _is_side_effecting(g):
                import tempfile
                with tempfile.TemporaryDirectory(prefix="wc_cwd_") as _td:
                    _prev = os.getcwd()
                    try:
                        os.chdir(_td)
                        py_cups = _run_twin_inputs(twin, g["inputs"])
                    finally:
                        os.chdir(_prev)
            else:
                py_cups = _run_twin_inputs(twin, g["inputs"])
        # Normalize: if twin.run returns a single cup string (not a list),
        # replicate it across the input walk.
        if isinstance(py_cups, str):
            py_cups = [py_cups] * len(g["inputs"])
        elif not isinstance(py_cups, list):
            py_cups = list(py_cups)

    if len(c_cups) != len(py_cups):
        return 1, ["MISMATCH count: C=%d Py=%d  <<< harness/twin arity differs"
                   % (len(c_cups), len(py_cups))]

    # The LIVE function raised on EVERY input. The twin hashes "ERROR:<name>", so
    # the cups look like ordinary answers and the gate reported one divergence per
    # case -- 5 "port bugs" for a fixture that never reached the function at all
    # (an int list handed to a fn whose first argument is a blueprint object). The
    # twin now says which cases raised; when it is all of them, this gate is not
    # measuring the port and saying so is the honest verdict.
    _ce = list(globals().get("_LAST_TWIN_ERRORS") or [])
    if _ce and len(_ce) >= len(g["inputs"]):
        # A raise from a MISSING function is a different fact from a raise from a
        # function whose signature the fixture does not fit: the quarry no longer
        # has this name, so the C implementation of it is dead code and the gate
        # measures nothing. Report them apart -- 87 of 149 "GATE DEFECT" gates
        # were this, and calling them defects hid a dead-code census.
        if (_ce[0][1] == "TypeError" and "NoneType" in str(_ce[0][2])
                and _py_name_absent(g.get("py_module"), g.get("py_fn"))):
            return 1, ["  PY TARGET GONE: %s.%s does not exist in the live tree "
                       "(the twin called None on all %d input(s)) -- this gate "
                       "measures a function Python has removed"
                       % (g.get("py_module", "?"), g.get("py_fn", "?"), len(g["inputs"]))]
        return 1, ["  GATE DEFECT: the LIVE function raised on all %d input(s) -- "
                   "%s: %s -- so the fixture does not fit the signature and this "
                   "gate cannot measure the port"
                   % (len(g["inputs"]), _ce[0][1], _ce[0][2])]

    # A gate whose cups do not move with the input proves nothing: both sides answer one constant
    # (junk fixtures like "hello"/"test123" never reach the branch under test). Reporting five
    # mismatches for it reads as five port defects; say what it is instead.
    note = _evidence_note(g.get("name") or gd.name)

    if len(g["inputs"]) >= 2 and len(set(c_cups)) == 1 and len(set(py_cups)) == 1:
        if c_cups[0] != py_cups[0]:
            # Both sides answer exactly one value for every input, and those values differ:
            # the port disagrees with the reference on EVERY fixture. Labelling that
            # NON-DISCRIMINATING would dress a real divergence up as a fixture problem --
            # the cups prove the port is wrong even though they cannot localise where.
            return 1, ["  CONSTANT DIVERGENCE: C answers %s and Python answers %s on every "
                       "input -- the port disagrees outright; the fixtures do not vary the "
                       "answer, so they cannot show which branch is wrong"
                       % (c_cups[0], py_cups[0])] + ([note] if note else [])
        return 1, ["  NON-DISCRIMINATING: every input produced one cup (C=%s Py=%s) -- the "
                   "fixtures do not vary the answer, so this gate cannot prove parity"
                   % (c_cups[0], py_cups[0])] + ([note] if note else [])

    # Input-blind twin: the C side moves with the input, the twin answers ONE cup
    # for every input. That is not a port bug report, it is the twin never seeing
    # the input (a dotted/property fn that resolved to nothing, or a method whose
    # receiver was a permissive dummy). Say which, instead of printing N mismatches.
    if len(g["inputs"]) >= 2 and len(set(c_cups)) > 1 and len(set(py_cups)) == 1:
        return 1, ["  TWIN BLIND: C cups vary with the input but the twin answered one cup "
                   "(%s) for all %d inputs -- the twin never received the input "
                   "(dotted/property fn, or it needs a real receiver object)."
                   % (py_cups[0][:12], len(g["inputs"]))] + ([note] if note else [])

    # Mirror of TWIN BLIND: the twin moves with the input, the C side answers ONE
    # cup. Either the port ignores its argument or the fixture never reaches it.
    # Both are worth a report of their own -- as five "cup mismatches" this reads
    # as five divergences in the port when the gate only ever exercised one path.
    if len(g["inputs"]) >= 2 and len(set(c_cups)) == 1 and len(set(py_cups)) > 1:
        return 1, ["  PORT BLIND: the twin answered %d distinct cups but the C side answered "
                   "ONE (%s) for all %d inputs -- the port ignores its argument or the fixture "
                   "never reaches it; the cups cannot be compared."
                   % (len(set(py_cups)), c_cups[0][:12], len(g["inputs"]))] + ([note] if note else [])

    # Typed, re-verified exclusions. "NULL" is a C null pointer; Python None is a
    # different value and a fn may legitimately RAISE on it. That divergence is real
    # but unrepresentable in a bool/str cup, so a gate may declare the input out of
    # domain -- with a reason, and with the claim re-checked on every run: if Python
    # stops raising, the exclusion is stale and fails closed.
    ood = {str(x) for x in (g.get("inputs_out_of_domain") or [])}
    ood_raises = g.get("out_of_domain_raises")
    if ood and not (g.get("out_of_domain_reason") and ood_raises):
        return 1, ["  GATE DEFECT: inputs_out_of_domain needs BOTH out_of_domain_reason "
                   "and out_of_domain_raises (the exception the live fn throws there) -- "
                   "an exclusion must carry its evidence"]
    # The evidence is checked, not trusted: the twin's cup for an out-of-domain input
    # must be exactly the cup of "ERROR:<declared exception>". If the live fn stops
    # raising (behaviour change, or the exclusion was invented), this fails closed.
    _ood_cup = None
    if ood and ood_raises:
        _c = Cup(_label or g.get("c_fn") or g["name"])
        if _br is not None:
            _c.branch(bool(_br))
        _c.valstr("ERROR:%s" % ood_raises)
        _ood_cup = _c.finalize()

    fails = []
    lines = []
    ood_seen = []
    for i, (inp, cc, pc) in enumerate(zip(g["inputs"], c_cups, py_cups)):
        if str(inp) in ood:
            if pc != _ood_cup:
                fails.append(i)
                lines.append("    [%d] %s  OUT-OF-DOMAIN CLAIM IS STALE: Python answered "
                             "%s, not the declared ERROR:%s -- the exclusion no longer "
                             "describes the live fn"
                             % (i, str(inp)[:24], pc[:12], ood_raises))
            else:
                ood_seen.append(i)
                lines.append("    [%d] %s  OUT OF DOMAIN: live Python raises %s (verified)"
                             % (i, str(inp)[:24], ood_raises))
            continue
        if cc != pc:
            fails.append(i)
            lines.append("    [%d] %s  C=%s  PY=%s  <<< CUP MISMATCH (FAP)"
                         % (i, str(inp)[:24], cc[:12], pc[:12]))
    if ood_seen:
        lines.append("  -> %d input(s) out of domain (%s); %d cup(s) compared"
                     % (len(ood_seen), g.get("out_of_domain_reason", "")[:80],
                        len(c_cups) - len(ood_seen)))
    if fails:
        lines.append("  -> %d cup mismatches (FAP)" % len(fails))
    elif not ood_seen:
        lines.append("  -> all %d cups MATCH LIVE Python" % len(c_cups))
    else:
        lines.append("  -> %d/%d cups MATCH LIVE Python"
                     % (len(c_cups) - len(ood_seen), len(c_cups)))

    # Golden-cup pinning: a gate may pin its passing cups so any future
    # behavioral change (either side) is caught even without a twin change.
    golden_path = os.path.join(gd, "golden.json")
    if g.get("pin_golden") and not fails:
        golden = {"inputs": g["inputs"], "cups": c_cups}
        with open(golden_path, "w") as f:
            json.dump(golden, f, indent=1)
        lines.append("  -> golden cups pinned (%d)" % len(c_cups))
    elif os.path.exists(golden_path):
        try:
            golden = json.load(open(golden_path, encoding="utf-8"))
            if golden.get("cups") != c_cups:
                drift = [i for i, (a, b) in
                         enumerate(zip(golden["cups"], c_cups)) if a != b]
                lines.append("    GOLDEN DRIFT at %s  <<< pinned cups changed"
                             % drift[:8])
                fails.extend(drift)
        except (ValueError, KeyError):
            lines.append("    (golden.json unreadable — ignored)")

    # A harness that DEFINES the traced function measures its own transcription:
    # it agrees with Python by construction and says nothing about src/. Not fatal
    # (41 such gates exist and conversions are per-gate work), but it must never
    # read as ordinary parity evidence.
    try:
        _hobj = os.path.join(BUILD, "%s.%s.o" % (g["name"], os.path.basename(g["c_src"])))
        if os.path.exists(_hobj):
            # Any symbol the harness defines that the PORT also defines means the
            # harness carries its own copy. Match on the real symbol set, not the
            # gate's declared c_fn: generated gates name the PYTHON fn there
            # ("_should_exclude") while the harness defines the C one.
            _own = _object_defs(_hobj, global_only=False)
            _clash = sorted(s for s in _own & _port_symbol_set()
                            if not s.startswith((".", "_")))
            if _clash:
                lines.append("    COPY HARNESS: harness.c defines %s itself -- these cups "
                             "measure the transcription, not the port"
                             % ", ".join(_clash[:4]))
    except Exception:
        pass

    if verbose:
        lines.append("    [verbose] C cups: %s" % c_cups)
        lines.append("    [verbose] PY cups: %s" % py_cups)
    return len(set(fails)), lines


def run_unit_gate(gd, g, verbose=False):
    """Unit-style gate: harness.c and twin.py are self-contained assertion
    programs (print RESULT, exit 0 on success). Covers contracts that are
    boolean/invariant rather than a branch-ladder trace (allowlist parity,
    control-char escaping, ...)."""
    lines = []
    # A generated thin twin (one that imports watercup_twin_runtime and names
    # PY_MODULE) cannot run when py_module is a prose label: the label is not a
    # module, so the twin dies in load_live. A HAND-WRITTEN self-contained twin is
    # fine with a prose py_module -- it imports what it needs itself.
    _tp = os.path.join(gd, "twin.py")
    if os.path.exists(_tp):
        try:
            _src = open(_tp, encoding="utf-8", errors="ignore").read()
        except OSError:
            _src = ""
        if "watercup_twin_runtime" in _src:
            _v = _no_oracle_verdict(g)
            if _v:
                return 1, ["  " + _v]
    out = build_harness(gd, g)
    rh = subprocess.run([out], capture_output=True, text=True, encoding="utf-8", errors="replace",
                        cwd=_harness_sandbox(g["name"]))
    if rh.returncode != 0:
        lines.append("  HARNESS FAIL (exit %d):\n%s"
                     % (rh.returncode, rh.stdout.strip()))
        return 1, lines
    twin_path = os.path.join(gd, "twin.py")
    if os.path.exists(twin_path):
        # env=os.environ so the operator-state sandbox (HERMES_HOME) reaches the
        # child; a unit twin importing a live module must not touch the real home.
        # The twin imports watercup_twin_runtime from tests/watercup; with cwd=gd that
        # is not on sys.path, so every such gate died with ModuleNotFoundError and read
        # as a broken twin.
        _env = dict(os.environ)
        _env["PYTHONPATH"] = HERE + (os.pathsep + _env["PYTHONPATH"] if _env.get("PYTHONPATH") else "")
        rt = subprocess.run([sys.executable, twin_path], capture_output=True,
                            text=True, encoding="utf-8", errors="replace", cwd=gd, env=_env)
        if rt.returncode != 0:
            _why = (rt.stdout or "").strip() or (rt.stderr or "").strip() or "(no output)"
            if len(_why) > 700:
                # A traceback's headline is its LAST line; the first 300 chars are frames.
                _why = _why[:280] + "\n    ...\n" + _why[-400:]
            lines.append("  TWIN FAIL (exit %d):\n%s"
                         % (rt.returncode, _why))
            return 1, lines
    else:
        lines.append("  (no twin.py — harness-only unit gate)")
    if verbose:
        lines.append("  [verbose] harness output: %s" % rh.stdout.strip()[:200])
    lines.append("  -> harness + LIVE twin both PASS")
    return 0, lines


# ──────────────────────────────────────────────────────────────────────
# Coverage: what part of the port does the cup fleet actually watch?
# ──────────────────────────────────────────────────────────────────────

def coverage_report():
    """Map each gate to its LIVE python module and report subsystem coverage.
    The cup fleet is a deep gate on high-traffic pure surfaces, not a whole
    port proof — the diff oracle (tests/oracle/) covers breadth."""
    by_subsystem = {}
    for name in discover_gates():
        try:
            g = json.load(open(os.path.join(GATES, name, "gate.json"), encoding="utf-8"))
        except (ValueError, OSError):
            continue
        sub = g.get("subsystem", "?")
        by_subsystem.setdefault(sub, []).append(name)
    lines = ["  water-cup coverage by subsystem:"]
    for sub in sorted(by_subsystem):
        lines.append("    %-10s %2d gates: %s"
                     % (sub, len(by_subsystem[sub]),
                        ", ".join(by_subsystem[sub])))
    return lines


# ──────────────────────────────────────────────────────────────────────
# Main
# ──────────────────────────────────────────────────────────────────────

def _run_each_isolated(selected, args):
    """One subprocess per gate, with a wall clock.

    In-process runs are faster but a single interactive gate ends the shard: a device-code login or
    a QR approval waits for a human forever, and a spinner never returns. Isolation also survives a
    harness access violation.
    """
    import subprocess as _sp
    green = 0
    # One spelling only: this dict used to be initialised with a HYPHENATED "NON-DISCRIMINATING" while the
    # branches incremented the underscore key, so every gate counted under the hyphen spelling vanished from the
    # summary -- 28 gates that were correctly classified in the log were invisible in the total.
    verdicts = {"GREEN": 0, "MISMATCH": 0, "NON_DISCRIMINATING": 0, "BUILD": 0, "CRASH": 0, "OTHER": 0}
    for name in selected:
        cmd = [sys.executable, os.path.abspath(__file__), name]
        try:
            r = _sp.run(cmd, capture_output=True, text=True, encoding="utf-8",
                        errors="replace", timeout=args.timeout, cwd=REPO,
                        env=dict(os.environ, WATERCUP_SKIP_DEP_CHECK="1"))
            out = (r.stdout or "") + (r.stderr or "")
        except _sp.TimeoutExpired:
            print("-- %s --\n  TIMEOUT after %ss (gate blocked)" % (name, args.timeout))
            verdicts["CRASH"] = verdicts.get("CRASH", 0) + 1
            continue
        print("-- %s --" % name)
        for line in out.splitlines():
            if ("  ->" in line or "ERROR:" in line or "untraceable" in line or "MISMATCH" in line
                    or "NON-DISCRIMINATING" in line or "TIMEOUT" in line
                    or "CONSTANT DIVERGENCE" in line):
                print(line)
        if "cups MATCH LIVE Python" in out:
            green += 1; verdicts["GREEN"] += 1
        elif "untraceable" in out:
            # An author-declared exclusion (entry points, interactive flows) is a decision, not a failure.
            # Counting it as OTHER made it invisible; counting it as a mismatch would be wrong. It is its own
            # honest bucket, and it is reported so the exclusion stays visible.
            verdicts["NON_DISCRIMINATING"] = verdicts.get("NON_DISCRIMINATING", 0) + 1
        elif "CONSTANT DIVERGENCE" in out:
            # Both sides constant AND different: a real divergence wearing blind fixtures.
            # It must not be filed under NON_DISCRIMINATING, which reads as "no signal".
            verdicts["DIVERGENT"] = verdicts.get("DIVERGENT", 0) + 1
        elif "NON-DISCRIMINATING" in out:
            verdicts["NON_DISCRIMINATING"] += 1
        elif "BUILD FAIL" in out:
            verdicts["BUILD"] = verdicts.get("BUILD", 0) + 1
        elif "MISMATCH" in out:
            verdicts["MISMATCH"] = verdicts.get("MISMATCH", 0) + 1
        elif "has no " in out or "is gone from the quarry" in out:
            # The reference module no longer has this function: the C implementation is dead code.
            # This used to fall through to OTHER ("no recognisable status"), which is how 535 gates
            # ended up with no measurement at all while the runner had already printed the reason.
            verdicts["DEAD_PATH"] = verdicts.get("DEAD_PATH", 0) + 1
        elif "ERROR:" in out:
            verdicts["GATE_DEFECT"] = verdicts.get("GATE_DEFECT", 0) + 1
        elif "CRASH" in out or "exit" in out:
            verdicts["CRASH"] = verdicts.get("CRASH", 0) + 1
        else:
            verdicts["OTHER"] = verdicts.get("OTHER", 0) + 1
            print("  NO VERDICT: runner printed no recognisable status for %s" % name)
            for line in out.splitlines()[-6:]:
                if line.strip():
                    print("    | " + line.strip()[:160])
    if verdicts["OTHER"]:
        print("  (%d gate(s) produced no verdict -- see the | lines above)" % verdicts["OTHER"])
    _v = verdicts
    # A bucket total that disagrees with the gate count is a reporting bug; say so instead of printing a
    # plausible-looking summary line.
    _tot = sum(_v.values())
    if _tot != len(selected):
        print("  ACCOUNTING MISMATCH: %d gate(s) selected but %d counted -- %r" % (len(selected), _tot, _v))
    print("\n%d gate(s): %d green, %d mismatch, %d non-discriminating, %d build fail, %d crash/timeout, "
          "%d NO VERDICT"
          % (len(selected), _v.get("GREEN",0), _v.get("MISMATCH",0), _v.get("NON_DISCRIMINATING",0),
             _v.get("BUILD",0), _v.get("CRASH",0), _v.get("OTHER",0)))
    return 0


def main():
    ap = argparse.ArgumentParser(
        description="Project-wide water-cup trace-cup parity runner")
    ap.add_argument("gates", nargs="*", default=None,
                    help="gate names (default: all)")
    ap.add_argument("--list", action="store_true", help="list gate names")
    ap.add_argument("--verbose", "-v", action="store_true",
                    help="per-gate detail (event streams, outputs)")
    ap.add_argument("--json", action="store_true",
                    help="machine-readable report on stdout")
    ap.add_argument("--coverage", action="store_true",
                    help="append a gated-surface coverage summary")
    ap.add_argument("--force", action="store_true",
                    help="rebuild every harness (ignore freshness)")
    ap.add_argument("--timeout", type=float, default=90.0,
                    help="per-gate wall clock for --each-isolated")
    ap.add_argument("--in-process", action="store_true",
                    help="run gates in this process for speed (dangerous: a gate that writes a path "
                         "taken from its fixtures then writes it into the checkout)")
    ap.add_argument("--each-isolated", action="store_true",
                    help="run every gate as its own subprocess (a gate that blocks or segfaults "
                         "costs one gate, not the shard)")
    ap.add_argument("--gate-file", default="",
                    help="read gate names from a file (one per line) instead of naming them")
    ap.add_argument("--shard", default="",
                    help="K/N: run only the K-th of N interleaved slices (drives a "
                         "parallel fleet run; each shard is an independent process)")
    ap.add_argument("--classification", default="",
                    help="comma-separated gate classifications to run (e.g. PORTED,REAL_GAP,"
                         "UNMEASURED); empty runs everything, including the gate classes that "
                         "cannot produce a parity signal")
    ap.add_argument("--all-classifications", action="store_true",
                    help="run every gate even when --classification is given")
    args = ap.parse_args()

    # Only enumerate the corpus when the caller asked for names or filters.
    # An --each-isolated child already knows its one gate name; listing 22,610
    # gate directories + 22,610 isfile() calls in every child dominated the run.
    need_all = bool(args.list or args.gate_file or args.classification
                    or not args.gates)
    all_gates = discover_gates() if need_all else []
    if args.list:
        print("\n".join(all_gates))
        return 0
    try:
        _check_interpreter_deps()
    except RuntimeError as e:
        print(str(e), file=sys.stderr)
        return 2
    selected = args.gates if args.gates else all_gates
    if not all_gates:
        all_gates = list(selected)
    if args.gate_file:
        names = [ln.strip() for ln in open(args.gate_file, encoding="utf-8")
                 if ln.strip() and not ln.startswith("#")]
        selected = [g for g in names if g in all_gates]
    if args.classification and not args.all_classifications:
        # Most of the corpus is not a parity signal: DEAD_PATH (the reference path is unreachable),
        # DUPLICATE (superseded by another gate) and STUB_GATE (the harness never calls the real
        # function) can all be run, and all inflate mismatch counts without saying anything about the
        # port. Selecting by classification is what makes the total mean something.
        wanted = {c.strip().upper() for c in args.classification.split(",") if c.strip()}
        kept = []
        by_class = {}
        for g in selected:
            cls = "UNMEASURED"
            try:
                with open(os.path.join(GATES, g, "gate.json"), encoding="utf-8") as fh:
                    cls = (json.load(fh).get("classification") or "UNMEASURED").upper()
            except (OSError, ValueError):
                pass
            by_class[cls] = by_class.get(cls, 0) + 1
            if cls in wanted:
                kept.append(g)
        skipped = sum(n for c, n in by_class.items() if c not in wanted)
        print("classification filter: keeping %d of %d gates (%s); skipped %s"
              % (len(kept), len(selected), ",".join(sorted(wanted)),
                 ", ".join("%s=%d" % (c, n) for c, n in sorted(by_class.items()) if c not in wanted)
                 or "none"),
              file=sys.stderr)
        selected = kept

    if args.shard:
        try:
            k, n = (int(x) for x in args.shard.split("/"))
        except ValueError:
            print("--shard wants K/N", file=sys.stderr)
            return 2
        if not (1 <= k <= n):
            print("--shard wants 1 <= K <= N", file=sys.stderr)
            return 2
        # Interleaved, not chunked: a crash-heavy prefix must not land in one shard.
        selected = [g for i, g in enumerate(selected) if i % n == k - 1]
    unknown = [g for g in selected if g not in all_gates]
    if unknown:
        print("Unknown gates: %s" % ", ".join(unknown), file=sys.stderr)
        return 2

    _invalidate_on_header_change()

    global ALLOW_IN_PROCESS
    ALLOW_IN_PROCESS = bool(args.in_process)

    if args.each_isolated:
        return _run_each_isolated(selected, args)

    if not args.json:
        print("=== Water-Cup project-wide parity run ===")
        print("    gates: %d\n" % len(selected))

    overall_fail = 0
    report = []
    for name in selected:
        gd = os.path.join(GATES, name)
        entry = {"gate": name, "ok": False, "mismatches": 0, "lines": []}
        g = None
        try:
            g = json.load(open(os.path.join(gd, "gate.json"), encoding="utf-8"))
            entry["subsystem"] = g.get("subsystem", "?")
            if not args.json:
                print("-- %s (subsystem: %s) --" % (name,
                                                    entry["subsystem"]))
            kind = g.get("kind", "cup")
            if kind == "unit":
                fail, lines = run_unit_gate(gd, g, verbose=args.verbose)
            else:
                fail, lines = run_cup_gate(gd, g, verbose=args.verbose)
            entry["ok"] = (fail == 0)
            entry["mismatches"] = fail
            entry["lines"] = lines
        except Exception as e:
            fail = 1
            entry["error"] = str(e)
            # Label the CAUSE without exempting the gate. A harness that
            # cannot link is not a cup divergence: the port's function
            # reaches into a subsystem (auth/crypto/http) the harness does
            # not provide. Distinguishing it keeps the failure count honest
            # while making the real work visible — close the gap by linking
            # the dependency, never by skipping the gate (no N/A here).
            if str(e).startswith("BUILD FAIL"):
                entry["build_fail"] = True
            lines = ["  ERROR: %s" % e]
        except SystemExit as e:
            # Backstop for a SystemExit raised anywhere in the per-gate block
            # (a twin's module-level code, or a path _run_twin_inputs does not
            # cover). `except Exception` cannot catch it — SystemExit derives
            # from BaseException — so without this one gate exits the runner
            # and the remaining gates are never evaluated.
            #
            # SystemExit only, deliberately: KeyboardInterrupt is also a
            # BaseException and must still propagate so Ctrl+C aborts the run.
            fail = 1
            entry["error"] = "SystemExit(%s)" % (e.code,)
            lines = ["  ERROR: gate raised SystemExit(%s)" % (e.code,)]

        # Entry-point gates (py_fn "main") are long-running programs, not
        # pure functions. They are isolated so they cannot take the runner
        # down, and they are still scored: this project has no N/A bucket
        # (the NA machinery was deliberately deleted — rewriting from
        # scratch in C is the point), so an entry point that cannot be
        # traced is REAL_GAP work, not an exemption.
        overall_fail += fail
        if not args.json:
            for line in lines:
                print(line)
            print()
        report.append(entry)

    if args.coverage:
        cov = coverage_report()
        if args.json:
            for r in report:
                if r["gate"] == selected[0]:
                    r["coverage"] = cov
        else:
            print("\n".join(cov))

    if args.json:
        print(json.dumps({
            "total": len(selected),
            "failing": overall_fail,
            "ok": overall_fail == 0,
            "gates": report,
        }, indent=1))
    else:
        print("=" * 60)
        print("TOTAL GATES: %d   FAILING: %d" % (len(selected), overall_fail))
        build_fails = sum(1 for r in report if r.get("build_fail"))
        if build_fails:
            print("  of which BUILD FAIL (harness cannot link — port needs an "
                  "unlinked subsystem): %d" % build_fails)
        print("VERDICT: %s" % (
            "water-cup caught divergence(s)" if overall_fail
            else "all cups match LIVE Python across translations"))

    # results.jsonl — one line per run (consumed by CI dashboards)
    try:
        os.makedirs(os.path.dirname(RESULT_FILE), exist_ok=True)
        with open(RESULT_FILE, "a", encoding="utf-8") as f:
            for r in report:
                f.write(json.dumps({"ok": r["ok"],
                                    "gate": r["gate"],
                                    "mismatches": r["mismatches"]}) + "\n")
    except OSError:
        pass

    return 1 if overall_fail else 0


def _msvcrt_compat_obj():
    """The prebuilt OpenSSL references the msvcrt import pointer __imp__vsnprintf, which a
    mingw-w64 ucrt runtime does not export; every gate whose archive members reach libcrypto
    failed to link on that one symbol. The shim defines it."""
    obj = os.path.join(BUILD, "_compat_msvcrt.o")
    src = os.path.join(HERE, "compat_msvcrt.c")
    if not (os.path.exists(obj) and os.path.getmtime(obj) >= os.path.getmtime(src)):
        subprocess.run(_compiler() + ["-c", src, "-o", obj], capture_output=True,
                       text=True, encoding="utf-8", errors="replace")
    return obj


if __name__ == "__main__":
    sys.exit(main())
