# AGENTS.md — slermes

> ## ⛔ DO NOT MAKE PYTHON
> **All tooling in this repository is C11.** Do not create, extend, or "just quickly write"
> a Python script to scan, classify, generate, rewrite or measure anything here.
> New tools go in `tools/<name>.c`. Read [`DO NOT MAKE PYTHON.md`](./DO NOT MAKE PYTHON.md)
> before you start.
>
> The only Python in this tree is the *reference under test*: `tests/watercup/**/twin.py`
> and the shared twin runtime. A twin is not a tool.

## What this repository is

`slermes` is a C11 port of the `hermes-agent` Python codebase. Parity is measured by
"watercup" gates: a generated harness links the C port, a Python twin links the live
function, and both emit a 16-hex-digit cup that must agree on the same inputs.

The reference checkout lives at `~/hermes-agent` (the quarry). Ports live in `src/`,
gates in `tests/watercup/gates/<gate>/`.

## Build and measure

```sh
source build/winlibs-env.sh            # winlibs UCRT toolchain, NOT MSYS2 mingw64
bash tools/fast.sh obj src/.../x.c     # compile one object, refresh the archive
bash tools/fast.sh gate <gate-name>    # rebuild harness + wc_fast verdict
bash tools/fast.sh suite [workers]     # parallel C suite
```

Fast tools, all C11:

| tool | job |
| --- | --- |
| `tools/areas.c` | area/coverage map |
| `tools/claims.c` | claim ledger |
| `tools/grade.c` | grading pass |
| `tools/pop_targets.c` | PoP target inventory |
| `tools/wc_census.c` | gate census: sentinel vs wired, arity drift, stubs, signatures |

## Verdict vocabulary (never invent a synonym)

`MATCH`, `MATCH REFUSED<n>`, `MISMATCH`, `RETURN SHAPE`, `NON-DISCRIMINATING`,
`PORT BLIND`, `TWIN BLIND`, `FIXTURE UNFIT`, `GATE DEFECT`, `PY TARGET GONE`,
`CONSTANT`, `REFIXTURED`, `UNPROVEN`, `ALREADY_VARIES`, `HARNESS FAIL`.

A gate is not green because a count moved. A gate is green because the tool that ran said
`MATCH` on inputs that move the answer.

## Working rules

1. **C11 only for tooling** (see the banner).
2. Never report a rising ported/annotated count as progress. `PoP:` comments are claims,
   not behaviour; only a running binary and a green gate count.
3. A red gate is sorted before it is fixed: port wrong, gate broken, or unmeasurable by
   construction (address reprs, `Path` objects, method receivers, wall-clock time).
4. Anything that produces a *believable* wrong answer is worse than a crash. Prefer
   `UNPROVEN` to `CONSTANT`, `GATE DEFECT` to `MISMATCH` over an address.
5. Commit to `main`, push with the portable git at
   `~/AppData/Local/hermes/tools/git-2.53.0-win32-x64`, and state what was measured.
6. **Slermes is Slermes** ([docs/slermes-organization.md](docs/slermes-organization.md)):
   owned code says slermes, never hermes (identity single-sourced in
   `include/slermes_identity.h`); no hardcoded box paths/versions/limits — probe,
   env-override, or revolver them. Gate tiers in order: UNMEASURED, DEAD_PATH,
   DUPLICATE, STUB_GATE, GAP.

## 60-second rule (standing order)

No single command, gate or tool invocation may run longer than **60 seconds**. If a job cannot finish in
60 s, it is not one job: chunk it, sample it, or bound it (`--limit`, `--jobs`, a batch file) so every
step reports inside the budget. A run that exceeds the budget is a design defect, not a reason to wait.

Corollary — the timeout is evidence. Before calling an audit broken because it exceeded the budget,
re-measure it with a bound (`--limit`, `--jobs`) inside 60 s; a cap that fires says the instrument was
unbounded, not that it cannot answer.

## Disk hygiene

`tests/watercup/build` held **48.3 GB**: 16,018 per-gate harness `.exe` files at 2.8 MB each = 44.9 GB,
all regenerable. `tools/fast.sh clean` deletes them (keeping the `wc_*` tools) and reports before/after;
it takes seconds and leaves ~3.3 GB. Run it after any fleet sweep. Harnesses are rebuilt on demand by
`fast.sh gate`, and a single rebuild is well inside the 60 s budget.
