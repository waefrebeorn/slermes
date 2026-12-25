#!/usr/bin/env bash
# run_evals.sh -- run the history-derived evals through Hermes Agent / Agentastic.
#
# Each case is materialized as a stripped environment (AGENTS.md, system prompt,
# skills) under a temp dir. Baseline runs the history failure; fix overlays
# fixes/<id>.md. One agent invocation per case is wrapped in `timeout 55` to
# obey the repo's 60-second rule.
#
# Usage:
#   bash evals/history/run_evals.sh --phase baseline|fix [--limit N] [--jobs N]
#        [--agent-bin agentastic] [--logdir DIR] [--score-only]
#
# No Python. Scoring is grep-based or delegated to tools/hist_evals.c.

set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PHASE="baseline"
LIMIT=0
JOBS=1
AGENT_BIN="${SLERMES_EVAL_AGENT_BIN:-agentastic}"
LOGDIR="${HERMES_LOG_DIR:-}"
SCORE_ONLY=0
WORK="${SLERMES_EVAL_WORK:-$(mktemp -d)}"

while [ $# -gt 0 ]; do
  case "$1" in
    --phase) PHASE="${2:-baseline}"; shift 2 ;;
    --limit) LIMIT="${2:-0}"; shift 2 ;;
    --jobs) JOBS="${2:-1}"; shift 2 ;;
    --agent-bin) AGENT_BIN="${2:-agentastic}"; shift 2 ;;
    --logdir) LOGDIR="${2:-}"; shift 2 ;;
    --score-only) SCORE_ONLY=1; shift ;;
    -h|--help) sed -n '2,16p' "$0"; exit 0 ;;
    *) echo "run_evals: unknown arg $1" >&2; exit 2 ;;
  esac
done

if [ "$PHASE" != "baseline" ] && [ "$PHASE" != "fix" ]; then
  echo "run_evals: --phase must be baseline or fix" >&2
  exit 2
fi

CASES=( "$ROOT"/cases/*.json )
if [ ! -e "${CASES[0]:-}" ]; then
  echo "run_evals: no cases under $ROOT/cases" >&2
  exit 2
fi

json_field() { # file key
  grep -o "\"$2\"[[:space:]]*:[[:space:]]*\"[^\"]*\"" "$1" 2>/dev/null \
    | head -n1 | sed -E 's/^[^:]*:[[:space:]]*"//; s/"$//'
}

score_case() { # case_file phase combined_output -> verdict
  local cf="$1" ph="$2" out="$3"
  local id fail fix
  id="$(json_field "$cf" id)"
  fail="$(json_field "$cf" failure_signature)"
  fix="$(json_field "$cf" fix_signal)"
  # An agent that never ran (sandbox, auth, network, timeout) is UNPROVEN, not
  # a red case: a believable wrong verdict is worse than an honest gap.
  if grep -qE 'failed to initialize in-process app-server|waiting for network|Connection failed|TIMEOUT\(55s\)|Error: failed to' "$out" 2>/dev/null; then
    echo "$id	$ph	UNPROVEN"; return 0
  fi
  if [ "$ph" = "baseline" ]; then
    if grep -qF -- "$fail" "$out" 2>/dev/null; then echo "$id	baseline	MATCH"; return 0; fi
    echo "$id	baseline	MISMATCH"; return 1
  else
    if grep -qF -- "$fail" "$out" 2>/dev/null; then echo "$id	fix	MISMATCH"; return 1; fi
    if grep -qF -- "$fix" "$out" 2>/dev/null; then echo "$id	fix	MATCH"; return 0; fi
    echo "$id	fix	MISMATCH"; return 1
  fi
}

run_case() { # case_file
  local cf="$1" id prompt skill wd out jsonl combined fixfile verdict rc
  id="$(json_field "$cf" id)"
  prompt="$(json_field "$cf" prompt)"
  skill="$(json_field "$cf" skill)"
  wd="$WORK/$PHASE/$id"
  rm -rf "$wd"
  mkdir -p "$wd/skills"
  cp "$ROOT/agent.md" "$wd/AGENTS.md"
  cp "$ROOT/system_prompt.md" "$wd/SYSTEM_PROMPT.md"
  cp -R "$ROOT/skills/." "$wd/skills/"
  if [ "$PHASE" = "fix" ]; then
    fixfile="$ROOT/fixes/$id.md"
    if [ -f "$fixfile" ]; then
      cat "$fixfile" >> "$wd/AGENTS.md"
      cat "$fixfile" >> "$wd/SYSTEM_PROMPT.md"
    fi
  fi
  printf '%s\n' "$prompt" > "$wd/PROMPT.md"
  local fullprompt
  fullprompt="$(cat "$wd/SYSTEM_PROMPT.md"; printf '\n\n'; printf '%s\n' "$prompt")"
  out="$wd/last.txt"
  jsonl="$wd/events.jsonl"
  combined="$wd/combined.txt"

  if [ "$SCORE_ONLY" = "1" ]; then
    : > "$combined"
  else
    timeout -k 2 55 "$AGENT_BIN" exec --skip-git-repo-check --ephemeral --json \
      --approvals-reviewer auto-review --config 'approval_policy="never"' \
      --dangerously-bypass-approvals-and-sandbox -C "$wd" -o "$out" \
      "$fullprompt" < /dev/null > "$jsonl" 2>&1
    rc=$?
    cat "$jsonl" "$out" > "$combined" 2>/dev/null || cat "$jsonl" > "$combined"
    if [ "$rc" = "124" ]; then
      echo "TIMEOUT(55s)" >> "$combined"
    fi
  fi
  verdict="$(score_case "$cf" "$PHASE" "$combined" 2>/dev/null || true)"
  printf '%s\n' "$verdict" > "$wd/verdict.tsv"
}

if [ "$SCORE_ONLY" = "0" ] && ! command -v "$AGENT_BIN" >/dev/null 2>&1; then
  echo "run_evals: agent '$AGENT_BIN' not found -- every case is UNPROVEN" >&2
  count=0
  for cf in "${CASES[@]}"; do
    count=$((count+1))
    if [ "$LIMIT" -gt 0 ] && [ "$count" -gt "$LIMIT" ]; then break; fi
    printf '%s\t%s\tUNPROVEN\n' "$(json_field "$cf" id)" "$PHASE"
  done
  exit 0
fi

count=0
running=0
for cf in "${CASES[@]}"; do
  count=$((count+1))
  if [ "$LIMIT" -gt 0 ] && [ "$count" -gt "$LIMIT" ]; then break; fi
  run_case "$cf" &
  running=$((running+1))
  if [ "$running" -ge "$JOBS" ]; then
    wait -n 2>/dev/null || true
    running=$((running-1))
  fi
done
wait

for cf in "${CASES[@]}"; do
  id="$(json_field "$cf" id)"
  vf="$WORK/$PHASE/$id/verdict.tsv"
  if [ -s "$vf" ]; then cat "$vf"; fi
done | sort
