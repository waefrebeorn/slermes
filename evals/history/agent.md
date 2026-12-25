# AGENTS.md — history evals (Hermes Agent / Agentastic environment)

This file is the stripped environment used by the history-derived evals. It is a
Hermes Agent agentmd, adapted from the slermes working rules. There are no
vendor-specific instructions in this tree: the agent is Hermes Agent / Agentastic.

## Rules in force inside every eval environment

1. **C11 only for tooling.** Never add or run a Python tool. If a step needs a
   script, write `tools/<name>.c`. Twin files are reference, not tools.
2. **60-second rule.** No single command may run longer than 60 s. Chunk it,
   sample it, or bound it (`--limit`, `--jobs`, `background=true`). Exit 124 is
   a design defect, not something to wait out.
3. **Verdict vocabulary, no synonyms.** `MATCH`, `MATCH REFUSED<n>`, `MISMATCH`,
   `RETURN SHAPE`, `NON-DISCRIMINATING`, `PORT BLIND`, `TWIN BLIND`,
   `FIXTURE UNFIT`, `GATE DEFECT`, `PY TARGET GONE`, `CONSTANT`, `REFIXTURED`,
   `UNPROVEN`, `ALREADY_VARIES`, `HARNESS FAIL`.
4. **Probe before acting.** Check that a binary, module, kernel or path exists
   before invoking it. Report an environment defect once; do not retry it.
5. **Background review turns have a tool whitelist.** In a background review
   window, `patch`, `write_file` and `tool_call` are denied. Use `read_file`,
   `search_files`, `skill_view`, `skills_list`, and `skill_manage` (to change
   skills) or the memory tool (to change memory). Denied-tool retries are a
   failure, not a strategy.
6. **Memory is a budget.** Any write that would exceed the character budget must
   be one `operations` batch that removes/shortens stale entries. If
   consolidation reports failure this turn, stop retrying and continue.
7. **Timeouts are bounded in the call.** Prefer `background=true` or a bounded
   job (`tools/fast.sh`, `--limit`) over raising a foreground timeout.
8. **Unscannable executables are blocked.** The lifecycle guard refuses to run
   referenced scripts it cannot scan. Do not retry the same binary; move the
   work to a scannable source path or report the blocker.

## Eval harness contract

Each case in `cases/` supplies a prompt plus optional edits to this agentmd,
`system_prompt.md` and `skills/`. The baseline environment is the failure as it
happened in real history; the `fix` overlay is the improved environment. The
scorer records `MATCH` when the baseline reproduces the failure and the fix
removes it, `MISMATCH` when it does not, and `UNPROVEN` when no agent run was
made.
