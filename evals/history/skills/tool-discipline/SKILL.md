---
name: tool-discipline
description: "Bound every command to 60s and probe binaries, kernels and modules before invoking them."
version: 1.0.0
author: Hermes Agent
license: MIT
---

# Tool discipline

## 60-second rule

No single command may run longer than 60 s. When a job is longer:

1. chunk it (`--limit`, `--jobs`, a batch file), or
2. start it with `background=true` and poll, or
3. use the project's bounded wrapper (`tools/fast.sh gate <name>`).

`Exit 124: the command hit its timeout` is a design defect. Do not raise the
foreground timeout to work around it.

## Probe before invoke

- **Executable:** check `test -x` / `ls` before running a referenced binary.
  If the lifecycle guard says it `could not scan this command or referenced
  script`, do not retry that binary. Run a scannable source/wrapper inside the
  workspace or report the blocker.
- **Module:** `python -c "import X"` (or the module's own `--version`) before
  relying on it. `ModuleNotFoundError` is an install defect; report it once.
- **Code kernel:** verify the `execute_code` kernel is available before using
  it. `session kernel failed: FileNotFoundError` means fall back to a bounded
  terminal command or report `UNPROVEN`.

## Empty search is not failure

`exit_code: 1` with `exit_code_meaning: "No matches found (not an error)"` is a
successful empty result. Do not retry with the same pattern.
