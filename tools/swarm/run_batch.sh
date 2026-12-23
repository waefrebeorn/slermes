#!/usr/bin/env bash
# tools/swarm/run_batch.sh -- run a batch of agentastic workers with a concurrency cap,
# then report each worktree's real diff / IMPLEMENTED marker. It does NOT merge:
# the orchestrator verifies build/gate and merges only real work.
#
# Usage: run_batch.sh <tasks.tsv> [max_parallel]
#   tasks.tsv lines: <name> TAB <worktree-relpath> TAB <prompt-relpath>
#   e.g.  assemble2  .swarm/wt-assemble2  .swarm/prompts/swarm-assemble2.txt
#
# Env: WSL=/c/Windows/System32/wsl.exe (default), AA=tools/aa_worker.sh
# Workers run via WSL (agentastic lives there), NOT via the bash aa_worker.sh (no
# agentastic on the MSYS PATH) and NOT via swarm.exe (exits 127 from the Hermes shell).
set -u
cd "$(git rev-parse --show-toplevel)" || exit 1
TASKS=${1:-}; MAX=${2:-4}
[ -f "$TASKS" ] || { echo "usage: $0 <tasks.tsv> [max_parallel]" >&2; exit 2; }
WSL=${WSL:-/c/Windows/System32/wsl.exe}
AA=${AA:-tools/aa_worker.sh}
LOG=${LOG:-/c/Users/eman5/AppData/Local/hermes/cache/scratch}
mkdir -p "$LOG"

running=0
while IFS=$'\t' read -r name wt prompt; do
  [ -z "${name:-}" ] && continue
  case "$name" in \#*) continue ;; esac
  # start a worker, respecting the cap
  while [ "$(jobs -rp | wc -l)" -ge "$MAX" ]; do sleep 2; done
  "$WSL" -d Ubuntu -u root -- bash "/mnt/c/Users/eman5/slermes/$AA" \
      "/mnt/c/Users/eman5/slermes/$wt" "/mnt/c/Users/eman5/slermes/$prompt" \
      > "$LOG/aa-$name.log" 2>&1 &
  echo "started $name (wt $wt)"
done < "$TASKS"
wait

echo "===== results ====="
fail=0
while IFS=$'\t' read -r name wt prompt; do
  [ -z "${name:-}" ] && continue
  case "$name" in \#*) continue ;; esac
  if git -C "$wt" diff --quiet 2>/dev/null && git -C "$wt" diff --cached --quiet 2>/dev/null; then
    echo "[NO DIFF] $name"
    fail=$((fail+1))
  elif [ -f "$wt/IMPLEMENTED" ]; then
    echo "[IMPLEMENTED] $name: $(git -C "$wt" diff --stat | tail -1)"
  else
    echo "[DIFF, NO MARKER] $name: $(git -C "$wt" diff --stat | tail -1)"
  fi
done < "$TASKS"
echo "no-diff count: $fail"
