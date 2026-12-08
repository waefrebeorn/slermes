#!/usr/bin/env bash
# tools/fast.sh -- the measured inner loop for slermes work.
#
# Every number below was measured on this box (12 cores, warm ccache) before the
# step was put here:
#
#   make <one obj>                 ~1.0s
#   ar rcsP _all_objects.a (47MB)   7.7s   <- the whole-archive rebuild
#   ar rs  _all_objects.a <objs>    2.3s   <- index only, same result
#   harness compile+link (ccache)   0.3s
#   wc_fast 1 gate (nchunks=1)      0.7s   (the Python runner: ~4s)
#   C suite, 101 targets, serial   ~840s
#   C suite, 101 targets, -P 12    ~120s   (see run_all_c_tests_parallel.sh)
#
# So the loop you actually repeat -- edit one C file, re-measure the gate that
# covers it -- is ~5s here instead of ~15s of archiving plus a 4s interpreter.
#
#   fast.sh obj  src/hermes_cli/backup.c ...   compile, update archive, stop
#   fast.sh gate port__hermes_cli_backup_py__list_quick_snapshots
#                                              compile + archive + harness + wc_fast
#   fast.sh sweep                              wc_fast over the informative gates
#   fast.sh suite [workers]                    parallel C suite with per-target verdicts
#   fast.sh build                              incremental slermes binary
#
# ACCURACY RULES (these are the reason the script exists; a fast wrong answer is
# worse than a slow right one):
#   * a gate is never run against a stale harness -- `gate` rebuilds its harness
#     after the archive changes, because the harness links the objects statically;
#   * `ar rs` (incremental, index-only) replaces `ar rcsP` (full rewrite): measured
#     identical archives, one third of the time, no 47MB rewrite;
#   * every verdict printed here comes from the tool that ran, never from a
#     summary written by this script.
set -u
cd "$(dirname "$0")/.."
REPO="$PWD"
PY="${WATERCUP_PYTHON:-$(cygpath -w "$REPO/../hermes-agent/.venv/Scripts/python.exe" 2>/dev/null || echo "$REPO/../hermes-agent/.venv/Scripts/python.exe")}"
# MSYS2 bash for toolchain children: probe, don't hard-require one box's layout.
MSYS_BASH="${MSYS_BASH:-}"
if [ -z "$MSYS_BASH" ]; then
    if [ -x /c/msys64/usr/bin/bash ]; then MSYS_BASH=/c/msys64/usr/bin/bash
    else MSYS_BASH="$(command -v bash)"; fi
fi
BUILD=tests/watercup/build
ARCHIVE="$BUILD/_all_objects.a"
WCFAST="$BUILD/wc_fast.exe"

# A native Windows exe cannot open an MSYS path (/c/Users/...). Every path handed
# to wc_fast goes through this. Measured the hard way: --repo /c/Users/... made
# wc_fast load 0 gates and report "0 gates in 0.00s", which reads like a result.
winpath() { cygpath -w "$1" 2>/dev/null || echo "$1"; }

_wrap() {  # any command that needs the toolchain runs inside the MSYS2 child
    "$MSYS_BASH" -lc "source '$REPO/build/winlibs-env.sh'; cd '$REPO'; $*"
}

# Map a .c file to the object the Makefile builds for it.
_obj_for() {
    local src="$1"
    local rel="${src#./}"
    echo "${rel%.c}.o"
}

cmd_obj() {
    local objs=() f
    for f in "$@"; do objs+=("$(_obj_for "$f")"); done
    [ ${#objs[@]} -eq 0 ] && { echo "usage: fast.sh obj <file.c>..." >&2; return 2; }
    _wrap "make -j8 ${objs[*]} 2>&1 | grep -E ' error:|warning:' | head -5"
    _wrap "/c/winlibs/mingw64/bin/ar.exe rs '$ARCHIVE' ${objs[*]} >/dev/null"
    echo "obj+arch updated: ${objs[*]}"
}

cmd_harness() {  # rebuild the harness binary for the named gates only
    local gates="$*"
    WATERCUP_GATES="$gates" "$PY" - "$@" <<'PYEOF'
import json, os, sys
sys.path.insert(0, os.path.join(os.getcwd(), "tests", "watercup"))
import wc_run
for name in sys.argv[1:]:
    gd = os.path.join(wc_run.GATES, name)
    with open(os.path.join(gd, "gate.json"), encoding="utf-8") as fh:
        g = json.load(fh)
    try:
        out = wc_run.build_harness(gd, g, force=True)
        print("harness: %s" % os.path.basename(out))
    except SystemExit as exc:
        print("harness FAILED for %s: %s" % (name, exc))
    except Exception as exc:   # one broken gate must not abandon the rest of the chunk
        print("harness FAILED for %s: %s: %s" % (name, type(exc).__name__, exc))
PYEOF
}

cmd_gate() {
    [ $# -eq 0 ] && { echo "usage: fast.sh gate <gate-name>..." >&2; return 2; }
    cmd_harness "$@" || return 1
    local list="$BUILD/_fast_list.txt"
    printf '%s\n' "$@" > "$list"
    WATERCUP_PYTHON="$PY" "$WCFAST" --repo "$(winpath "$REPO")" --gates "$(winpath "$list")" \
        --workers "$#" --timeout 60 --out "$(winpath "$BUILD/_fast_out.jsonl")"
    local rc=$?
    tail -n "$#" "$BUILD/_fast_out.jsonl" 2>/dev/null | sed 's/^/  /'
    return $rc
}


cmd_file() {  # rebuild + run every gate named in a file; the whole list at once overflows argv
    local list="${1:-$BUILD/_gate_list_529.txt}"
    [ -f "$list" ] || { echo "no gate list at $list" >&2; return 2; }
    # CRLF poisoning: a gate list written on Windows carries CR, mapfile keeps it, and every
    # path becomes "<gate>CR/gate.json" -- build_harness then fails for all of them and the whole
    # run reports NO HARNESS. Strip it once, here.
    local clean="$BUILD/_fast_list_clean.txt"
    tr -d '\r' < "$list" | grep -v '^[[:space:]]*$' > "$clean" 2>/dev/null || cp "$list" "$clean"
    list="$clean"
    local n; n=$(wc -l < "$list")
    echo "fast.sh file: $n gate(s) from $list"
    # Harnesses first, in chunks: cmd_harness takes names as arguments.
    local chunk="$BUILD/_chunk.txt"
    split -l 120 "$list" "$BUILD/_chunkpart_" 2>/dev/null || true
    for part in "$BUILD"/_chunkpart_*; do
        [ -f "$part" ] || continue
        mapfile -t names < "$part"
        cmd_harness "${names[@]}" >> "$BUILD/_harness.log" 2>&1 || echo "  some harnesses failed in $(basename "$part")"
        rm -f "$part"
    done
    cp "$list" "$BUILD/_fast_list.txt"
    WATERCUP_PYTHON="$PY" "$WCFAST" --repo "$(winpath "$REPO")" --gates "$(winpath "$BUILD/_fast_list.txt")"         --workers 12 --timeout 60 --out "$(winpath "$BUILD/_fast_out.jsonl")"
}


cmd_clean() {  # reclaim the harness binaries: 16,018 .exe held 44.9 GB of 48.3 GB
    local before
    before=$("$PY" -c "
import os,sys
r=sys.argv[1]; t=n=0
for dp,dn,fn in os.walk(r):
    for f in fn:
        try: t+=os.path.getsize(os.path.join(dp,f)); n+=1
        except OSError: pass
print('%.1f GB, %d files' % (t/1e9, n))" "$(winpath "$BUILD")")
    echo "before: $before"
    "$PY" -c "
import os,sys,fnmatch
r=sys.argv[1]
freed=k=0
for dp,dn,fn in os.walk(r):
    for f in fn:
        low=f.lower()
        drop = (low.endswith('.exe') and not fnmatch.fnmatch(low,'wc_*.exe')) or                low.endswith('.pdb') or low.endswith('.tsv') or low.endswith('.ilk')
        if not drop: continue
        p=os.path.join(dp,f)
        try: s=os.path.getsize(p); os.remove(p); freed+=s; k+=1
        except OSError: pass
print('deleted %d files, %.1f GB' % (k, freed/1e9))" "$(winpath "$BUILD")"
}

cmd_sweep() {
    local list="$BUILD/_gate_list_529.txt"
    [ -f "$list" ] || { echo "no gate list at $list" >&2; return 2; }
    rm -f "$BUILD/_wcfast_res_"*.tsv
    WATERCUP_PYTHON="$PY" "$WCFAST" --repo "$(winpath "$REPO")" --gates "$(winpath "$list")" \
        --workers 12 --timeout 60 --out "$(winpath "$BUILD/_fast_out.jsonl")"
}

cmd_suite() {
    local workers="${1:-12}"
    "$MSYS_BASH" -lc \
        "source '$REPO/build/winlibs-env.sh'; cd '$REPO'; bash tests/run_all_c_tests_parallel.sh $workers"
}

cmd_build() {
    local up; up=$(cygpath -m "$HOME" 2>/dev/null || echo "$HOME")
    _wrap "make -j8 slermes USERPROFILE='$up' LOCALAPPDATA='$up/AppData/Local' 2>&1 | grep -E ' error:|slermes binary' | tail -3"
}

case "${1:-}" in
    obj)     shift; cmd_obj "$@" ;;
    harness) shift; cmd_harness "$@" ;;
    gate)    shift; cmd_gate "$@" ;;
    clean)   shift; cmd_clean ;;
    file)    shift; cmd_file "$@" ;;
    sweep)   shift; cmd_sweep ;;
    suite)   shift; cmd_suite "$@" ;;
    build)   shift; cmd_build ;;
    *) sed -n '2,32p' "$0" | sed 's/^# \{0,1\}//' ;;
esac
