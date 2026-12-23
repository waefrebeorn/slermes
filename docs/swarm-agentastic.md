# MEGA SWARM CODE — agentastic worker

Slermes can run coding tasks in parallel, one git worktree per task, with a single
PASS/FAIL manager verdict. This adds a real external worker: WSL Ubuntu + the
`agentastic` CLI (`agentastic exec`), which writes into the worktree and drops an
`IMPLEMENTED` marker when it is done.

## Components

- `tools/swarm.c` / `tools/swarm.exe` — task manager. Tasks file lines are
  `name<TAB>command`. Each task gets `.swarm/wt-<idx>-<slug>` on branch
  `swarm/<idx>-<slug>`; the manager runs the command in that worktree and prints
  `[PASS] name exit=0` / `[FAIL] name exit=N`, then `PASS: x passed, y failed`
  and exits 0 iff every task passed.
- `tools/aa_worker.cmd` + `tools/aa_worker.sh` — one worker: converts the
  worktree to a Linux path, runs `agentastic exec --json -s workspace-write
  --trust --config 'approval_policy="never"'` with the prompt file, waits for
  `IMPLEMENTED`, exits 0 only then (4 = no marker, 2/3 = usage/path, 5 = agentastic missing).
- `tools/aa_b64.c`, `tools/aa_sha256.c` — two verified worker outputs (clean
  `-Wall -Wextra -Werror`, selftests pass, sha256 matches the known `abc` digest).

## Run

```bat
:: from the repo root, with portable git on PATH for worktrees
set GIT_EXEC_PATH=%LOCALAPPDATA%\hermes\tools\git-2.53.0-win32-x64\mingw64\libexec\git-core
set GIT_SHELL=%LOCALAPPDATA%\hermes\tools\git-2.53.0-win32-x64\usr\bin\sh.exe
unset GIT_CONFIG_GLOBAL GIT_CONFIG_SYSTEM
tools\swarm.exe .swarm\pilot3.tsv --max 2
```

`tools/pilot3.tsv` (example):

```
r1-b64	C:/Users/eman5/slermes/tools/aa_worker.cmd /mnt/c/Users/eman5/slermes/.swarm/prompts/aa-b64.txt
r1-sha256	C:/Users/eman5/slermes/tools/aa_worker.cmd /mnt/c/Users/eman5/slermes/.swarm/prompts/aa-sha256.txt
```

The worker derives the worktree from the current directory (the swarm sets it),
so the task line only needs the prompt path.

## Verified

- `aa_b64.c`: clean with `-std=c11 -O2 -Wall -Wextra -Werror`; `--selftest` OK;
  `hello world` -> `aGVsbG8gd29ybGQ=`.
- `aa_sha256.c`: clean with the same flags; `--selftest` OK;
  stdin `abc` -> `ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad`.
- Swarm manager: 1-task trivial run PASS with the same batch (exit 0).

## Notes
- `agentastic` runs in WSL (`wsl -d Ubuntu -u root`) and needs no login for
  `exec`; `approval_policy="never"` avoids the non-interactive approval warning.
- The worker writes the marker only after the agent reports DONE, so a FAIL means
  the batch exited non-zero or no marker appeared.
- `tools/swarm.exe` exits 127 when launched directly from the Hermes shell in
  this environment; the same task/batch runs correctly through
  `cmd.exe /c` (used by the verified runs). Fix the launcher before trusting
  the tool for unattended use.

## Working invocation (proven on this box)
- `agentastic` is in WSL, not on the MSYS/bash PATH, and `swarm.exe` exits 127
  from the Hermes shell. The reliable path is the direct WSL call:
  `wsl.exe -d Ubuntu -u root -- bash <repo>/tools/aa_worker.sh <worktree-win-or-linux> <prompt-linux>`
  (`aa_worker.sh` does the agentastic exec + IMPLEMENTED check; exit 4 = no marker).
- `tools/aa_worker.cmd` now resolves both worktree and prompt to WSL paths via
  `wslpath` (no baked drive/case), so `swarm.exe` unattended works when invoked
  with the full `/c/Windows/System32/cmd.exe` path.
- Concurrency: the Agentastic docs say review capacity sets the limit, not
  compute. Past ~6-8 parallel workers, no-op/timeout runs climb (hermes4/5/8/9
  no diff, audit rc=124). Cap parallelism (`run_batch.sh <tsv> [max]`) and
  retry no-ops rather than stacking.
- Corrupt worktrees (staged deletions across `.ccache/.github/...`) are a known
  failure mode: delete the worktree dir + `git worktree prune` + drop the branch;
  never merge them.
- Verify before merge: real diff (`git diff --stat`), build RC 0 for each changed
  C file, and the gate MATCH for stub ports. No `IMPLEMENTED` without a diff;
  no merge of a no-op or corrupt worktree.