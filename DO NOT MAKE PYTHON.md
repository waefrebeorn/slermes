# DO NOT MAKE PYTHON

**Hard rule for this repository: tooling is C11. Do not write Python tools.**

This file exists so the rule is impossible to miss. It is referenced from `AGENTS.md`, and
it applies to every agent and every human working in `slermes`.

## The rule

- New tools go in `tools/<name>.c`, compiled with the same toolchain as the product:
  `source build/winlibs-env.sh` then `gcc -std=c11 -O2 ...` (winlibs, not MSYS2 mingw64 —
  only winlibs' UCRT headers declare `timespec_get`).
- Scan, classify, generate, rewrite, measure: all of it belongs in C11 next to `areas.c`,
  `claims.c`, `grade.c`, `pop_targets.c`.
- Existing Python helpers (`tools/*.py`, `tests/watercup/*.py` harness twins) are not a
  licence to add more. The twins stay because they *are* the Python reference under test;
  a twin is not a tool. Everything around them moves to C.
- If a step feels easier in Python, that is the moment to remember why it must not be:
  a Python tool that measures a Python-to-C port can silently share the port's own
  mistakes, and it drags an interpreter into a build that exists to prove C behaviour.

## What to say instead

When a task needs a script, the answer is:

```
tools/<name>.c      the tool
tools/Makefile      or the existing build rule
```

and a single `gcc -std=c11 -O2 -Ilib -Ilib/libjson ... -o` line recorded in the header
comment so the next person can rebuild it without guessing.

## Why it is not negotiable

The measurement layer must be as honest as the thing it measures. Every false verdict in
this tree — `CONSTANT` that was a skipped probe, `PORT BLIND` over a correct port,
`MATCH` over a fixture nobody read — came from tooling that was easier to write than to
trust. C11 makes the cost of a wrong shortcut visible at compile time.

_If you are an agent reading this mid-task: stop, put the Python down, and write the C tool._
