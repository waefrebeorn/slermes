#!/usr/bin/env bash
# tools/aa_worker.sh - run one agentastic exec inside a worktree (called from WSL).
# Usage: aa_worker.sh <worktree-path(windows or unix)> <prompt-linux-path>
set -u
LP="${1:-}"
PF="${2:-}"
[ -n "$LP" ] || exit 2
[ -n "$PF" ] || exit 2
[ -f "$PF" ] || exit 3
case "$LP" in
  [a-zA-Z]:*|\\*) LP="$(wslpath -u "$LP" 2>/dev/null)" ;;
esac
[ -n "$LP" ] || exit 3
export PATH="$HOME/.agentastic/bin:$PATH"
command -v agentastic >/dev/null 2>&1 || exit 5
cd "$LP" || exit 3
timeout 900 agentastic exec --json -s workspace-write --trust --config 'approval_policy="never"' "$(cat "$PF")" > /tmp/aa-worker.log 2>&1
rc=$?
if [ "$rc" -ne 0 ]; then exit "$rc"; fi
if [ -f IMPLEMENTED ]; then exit 0; fi
exit 4