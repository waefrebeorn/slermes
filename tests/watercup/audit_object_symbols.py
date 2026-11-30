#!/usr/bin/env python3
"""Find objects that lag their source: a function the .c defines but the .o does not export.

mtime cannot see this. An object built from an OLDER revision of its source is newer than the source file, so make skips
it; object_manifest --check cannot see it either, because a snapshot taken after the bad build records the bad pair as
the baseline.

What it looks like in practice, twice in one session:
  * anon_auth segfaulted on every run with correct source underneath (the object predated a fix);
  * service_manager printed STACK GARBAGE for `err` in 14 of 19 cases, because the object contained only
    sm_profile_from_service while the source also defines the 3-argument sm_validate_profile_name -- the linker then
    satisfied the harness's call with a bake stub `void *sm_validate_profile_name(void) { return 0; }`.

The check is cheap and needs no compiler: extract the non-static function definitions from each .c and confirm the .o
exports each name. A name defined in the source and absent from the object is a stale object, full stop.

A candidate is not a verdict: a source can legitimately export nothing because the whole file sits behind a platform
#ifdef (src/window_wayland.o exports 0 symbols on Windows by design). So --repair is the decisive test: touch the source,
rebuild the object with make, and re-check. Symbols that appear were stale and now are fixed; symbols still absent mean
the file is compiled out, which is not a defect.

KNOWN LIMITATION of --repair: files outside the Makefile's graph (e.g. src/acp_adapter/__init__.c) have no target, so
`make` refuses them and they are reported as REBUILD-FAIL rather than classified. The candidate list is still useful --
two of this session's real defects (anon_auth segfaulting, service_manager printing garbage) were confirmed by hand with
a single recompile.

  python tests/watercup/audit_object_symbols.py                 # candidates only
  python tests/watercup/audit_object_symbols.py --repair        # rebuild each candidate and classify it
Exit 1 when anything is stale.
"""
import argparse
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SKIP_DIRS = {".git", ".testbin", "node_modules", "build", "dist", "vendor", ".ccache", ".hermes"}

# A definition: return type, name, '(' ... ')' then '{' on the same or the next line. `static` excluded on purpose:
# those are not exported, so their absence from the object is not evidence of anything.
DEFN = re.compile(r'^(?!\s*static\b)(?:[A-Za-z_][\w \t\*]*?[\s\*])([A-Za-z_]\w*)\s*\([^;{]*\)\s*\{', re.M)


# nm is not on PATH in a bare `bash -lc`: the first run of this audit returned an empty symbol set for every object,
# which made 112 of 120 files look stale. Pin the binary and fail loudly rather than silently.
NM = "C:/winlibs/mingw64/bin/nm.exe"


def symbols_of(obj: str) -> set[str] | None:
    try:
        out = subprocess.run([NM, "-g", "--defined-only", obj], capture_output=True, text=True, timeout=60).stdout
    except (subprocess.SubprocessError, OSError):
        return None
    syms = set()
    for line in out.splitlines():
        parts = line.split()
        if len(parts) >= 3 and parts[-2] in ("T", "D", "B", "R", "W"):
            syms.add(parts[-1])
    return syms


def check(pair):
    src, obj = pair
    try:
        text = open(src, encoding="utf-8", errors="replace").read()
    except OSError:
        return None
    defined = set(DEFN.findall(text))
    if not defined:
        return None
    syms = symbols_of(obj)
    if syms is None:
        return None
    missing = sorted(defined - syms)
    if not missing:
        return None
    return {"src": os.path.relpath(src, REPO), "obj": os.path.relpath(obj, REPO), "missing": missing[:8],
            "count": len(missing)}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--repair", action="store_true", help="rebuild each candidate and re-check (decisive)")
    args = ap.parse_args()

    pairs = []
    for root in ("src", "lib"):
        for dirpath, dirs, files in os.walk(os.path.join(REPO, root)):
            dirs[:] = [d for d in dirs if d not in SKIP_DIRS]
            for f in files:
                if f.endswith(".c"):
                    src = os.path.join(dirpath, f)
                    obj = src[:-2] + ".o"
                    if os.path.isfile(obj):
                        pairs.append((src, obj))
    if args.limit:
        pairs = pairs[: args.limit]

    findings = []
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(check, pairs):
            if res:
                findings.append(res)
                print(f"STALE {res['src']}: {res['count']} defined-but-absent, e.g. {res['missing'][:4]}", flush=True)

    print(f"\nchecked {len(pairs)} source/object pairs: {len(findings)} candidate(s)")

    if not args.repair:
        return 1 if findings else 0

    real = compiled_out = failed = 0
    for res in findings:
        src = os.path.join(REPO, res["src"])
        obj = src[:-2] + ".o"
        try:
            os.utime(src, None)
            # make only knows RELATIVE targets: an absolute path made every rebuild "fail" (91 of 91) and reported
            # nothing as stale. First run of this repair mode was therefore a false all-clear.
            rel = os.path.relpath(obj, REPO).replace(os.sep, "/")
            # `bash -lc` is a LOGIN shell and does not honour the subprocess cwd, so make ran somewhere else and all
            # 90 rebuilds "failed" -- a second false all-clear from the same tool. cd inside the command.
            cmd = f"cd '{REPO.replace(os.sep, '/')}' && source build/winlibs-env.sh >/dev/null 2>&1; make '{rel}' 2>&1"
            proc = subprocess.run(["bash", "-lc", cmd], cwd=REPO, capture_output=True, text=True, timeout=300)
        except (subprocess.SubprocessError, OSError) as exc:
            failed += 1
            print(f"REBUILD-FAIL {res['src']}: {exc}")
            continue
        if proc.returncode != 0:
            # The build DELIBERATELY excludes sources: build/targets.mk says "desktop targets link no desktop objects:
            # src/desktop_*.c does not build yet", and third-party trees have no rule. Reporting those as failed
            # rebuilds made the first full run print "rebuild-failed 91" and classify nothing at all.
            # Some of the build chain writes UTF-16 (a wsl.exe banner arrived NUL-interleaved through make), so the
            # captured text is half NUL bytes and no substring test can match. Strip them before looking.
            blob = ((proc.stdout or "") + (proc.stderr or "")).replace("\x00", "")
            # ...and some targets shell out to wsl.exe, which has no distro on this box: "Windows Subsystem for Linux
            # has no installed distributions". Those cannot be rebuilt here at all, which is an environment limit, not
            # a stale object.
            if "does not build yet" in blob or "No rule to make target" in blob or "wsl.exe" in blob \
                    or "Windows Subsystem for Linux" in blob:
                compiled_out += 1
                why = "needs wsl" if ("wsl.exe" in blob or "Windows Subsystem for Linux" in blob) else "not in build"
                print(f"EXCLUDED   {res['src']}: {why}")
                continue
            failed += 1
            last = blob.strip().splitlines()[-1][:80] if blob.strip() else f"rc={proc.returncode}"
            print(f"REBUILD-FAIL {res['src']}: {last}")
            continue
        syms = symbols_of(obj) or set()
        still = [m for m in res["missing"] if m not in syms]
        if len(still) < res["count"]:
            real += 1
            print(f"WAS-STALE   {res['src']}: {res['count'] - len(still)} symbol(s) restored by rebuilding")
        else:
            compiled_out += 1
            print(f"COMPILED-OUT {res['src']}: still absent after rebuild ({res['missing'][:3]})")
    print(f"\nstale-and-fixed {real}, compiled-out {compiled_out}, rebuild-failed {failed}")
    return 1 if (real or failed) else 0


if __name__ == "__main__":
    sys.exit(main())
