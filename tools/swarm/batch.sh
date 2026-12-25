#!/usr/bin/env bash
# .swarm/batch.sh -- one command per batch: new / verify / merge / status.
#
#   batch.sh new   <name>            worktree+branch from main (no edits)
#   batch.sh verify <name>           refuse no-op, build every changed .c (RC 0)
#   batch.sh merge  <name>           verify, merge -X ours, report
#   batch.sh status                  table of swarm/* branches vs main
#
# Invariant: a branch with no insertions is never merged. A build failure is never
# merged. Merging always uses -X ours so an earlier batch's file wins conflicts.
set -u
_root=$(git rev-parse --show-toplevel 2>/dev/null) || _root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$_root" || exit 1
MAIN=main
WTROOT=.swarm
LOG=$(mktemp)

die() { echo "FAIL: $*" >&2; exit 1; }

changed_srcs() { # $1 = branch; prints .c/.h files changed vs merge base
  git diff --name-only "$MAIN...$1" -- src tools include | grep -E '\.(c|h)$' || true
}

cmd_new() {
  local name=$1; shift
  local wt="$WTROOT/wt-$name"
  [ -e "$wt" ] && die "worktree exists: $wt"
  git rev-parse --verify "$MAIN" >/dev/null || die "no main"
  git worktree add -b "swarm/$name" "$wt" "$MAIN" || die "worktree add failed"
  echo "OK $wt  branch swarm/$name  base $(git rev-parse --short "$MAIN")"
  [ $# -gt 0 ] && echo "batch files: $*"
  echo "next: edit those files in $wt, commit there, then: batch.sh verify $name"
}

cmd_verify() {
  local name=$1
  local br="swarm/$name"
  git rev-parse --verify "$br" >/dev/null 2>&1 || die "no branch $br"
  local stat
  stat=$(git diff --shortstat "$MAIN...$br" -- src tools include)
  echo "diff ${MAIN}...$br: ${stat:-NO DIFF}"
  echo "$stat" | grep -q 'insertions' || die "no insertions -- no-op batch, drop it"
  local files; files=$(changed_srcs "$br")
  [ -n "$files" ] || die "no .c/.h files changed"
  # One make + one archive index update for the whole batch. fast.sh obj takes
  # the full file list; calling it per file rewrote the 47 MB archive index N times.
  # shellcheck disable=SC2086
  if ! bash tools/fast.sh obj $files >"$LOG" 2>&1; then
    echo "BUILD FAIL for: $files"
    grep -iE 'error|undefined' "$LOG" | head -5
    die "build failure -- do not merge"
  fi
  echo "build OK: $files"
  echo "VERIFIED $name: real diff + all changed C files build RC 0"
}

cmd_merge() {
  local name=$1
  local br="swarm/$name"
  cmd_verify "$name" || exit 1
  git merge "$br" --no-ff -m "$name: verified batch" -X ours || die "merge failed"
  echo "MERGED $br (conflicts: main wins)"
  git status --short | head -5
}

cmd_status() {
  printf '%-34s %-28s %s\n' BRANCH DIFF main... VS WT
  for br in $(git for-each-ref --format='%(refname:short)' refs/heads/swarm/); do
    local d n wt
    d=$(git diff --shortstat "$MAIN...$br" -- src tools include | tr -d '\n')
    n=${d:-NO DIFF}
    wt=$(git worktree list --porcelain | awk -v b="$br" 'index($0,b){getline; print; exit}')
    printf '%-34s %-28s %s\n' "$br" "$n" "${wt:-}"
  done
}

case "${1:-}" in
  new)    shift; cmd_new "$@" ;;
  verify) shift; cmd_verify "$@" ;;
  merge)  shift; cmd_merge "$@" ;;
  status) cmd_status ;;
  *) echo "usage: batch.sh new|verify|merge <name> | status"; exit 2 ;;
esac
