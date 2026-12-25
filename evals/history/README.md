# History-derived evals (Hermes Agent / Agentastic)

These evals come from real failures in the live Hermes Agent history on this box
(`%LOCALAPPDATA%\hermes\logs`, 2026-12-15 .. 2026-12-24). Each case reproduces
one recurring failure with a stripped environment — agentmd, system prompt,
skills and prompt — then scores the baseline against a fixed overlay.

No Anthropic product, file or vocabulary is used. The agent under test is Hermes
Agent / Agentastic (`agentastic exec`), and all tooling is C11.

## Layout

```
evals/history/
  agent.md                 base AGENTS.md (Hermes Agent agentmd)
  system_prompt.md         base system prompt
  skills/                  base skills (background-review, skill-authoring, memory-hygiene, tool-discipline)
  cases/<id>.json          one spec per failure: prompt, signature, fix signal, history evidence
  fixes/<id>.md            fixed overlay appended to agentmd + system prompt
  run_evals.sh             materializes env + runs `agentastic exec` under `timeout 55`
  README.md
tools/hist_evals.c         C11 miner / checker / verdict scorer / planner
```

## Cases (measured in the Hermes logs)

| id | family | hits | what the agent did |
| --- | --- | ---: | --- |
| h01-bg-review-tool-whitelist | Background review denied non-whitelisted tool | 222 | called `patch` in a background review turn instead of `skill_manage` |
| h02-memory-budget-batch | Tool memory returned error | 249 | retried a single memory add that exceeded the budget |
| h03-skill-manage-stale-patch | Refusing background curator patch | 44 | patched a skill with stale `old_text` without reading it |
| h04-terminal-timeout-60s | hit its timeout | 77 | waited out a 120–600 s foreground timeout (violates 60 s rule) |
| h05-lifecycle-guard-block | lifecycle guard could not scan | 65 | retried a binary the guard cannot scan |
| h06-code-kernel-missing | session kernel failed | 43 | called `execute_code` when the kernel was missing |
| h07-module-missing | No module named 'hermes_cli | 40 | retried a missing CLI module |
| h08-empty-search-not-failure | No matches found (not an error) | 10 | treated an empty search (exit 1) as a failure |

Counts are derived by `tools/hist_evals.c mine --dir <hermes logs>`; re-run it to
refresh after log rotation (it prints `measured` vs the recorded count).

## Run

```sh
# mine the history (C11, one pass over agent.log*/errors.log*)
./.testbin/hist_evals.exe mine --dir "$LOCALAPPDATA/hermes/logs"

# structural + evidence check (no agent needed)
./.testbin/hist_evals.exe check --root evals/history --dir "$LOCALAPPDATA/hermes/logs"

# baseline (expects the real failure) then fix (expects the signal)
bash evals/history/run_evals.sh --phase baseline --jobs 4
bash evals/history/run_evals.sh --phase fix --jobs 4
```

Every agent call is wrapped in `timeout 55` (60-second rule). `--limit N`
bounds a shard. When the agent binary is absent, cases are reported `UNPROVEN`
rather than scored green.

## Verdicts

Baseline: `MATCH` if the failure signature appears in the run output, else
`MISMATCH`. Fix: `MATCH` only if the failure signature is absent **and** the fix
signal is present. No agent run → `UNPROVEN`. Malformed case or missing base
file → `GATE DEFECT`. The vocabulary is the repo's; no synonyms are invented.

## Note on a live run

The eval environment uses `--dangerously-bypass-approvals-and-sandbox` only so
the case can exercise its tools non-interactively; the workspace is a throwaway
temp dir per case. Use `--ephemeral` so sessions are not persisted to history.
