<!-- PARITY:AUTO -->
| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._
<!-- /PARITY:AUTO -->

# Better than them — the standing claim, and what backs it

**The mission: Slermes is the product. Hermes is the legacy it replaces.**

That ordering decides everything else on this page. We do not write Python, we do not maintain Python, and we do not ask
Python to change so that parity is easier. Python's source is a **behavioural reference** we consult while porting -- the
spec of what the old thing did -- and nothing more. When the C and the Python disagree, the question is never "which should
we edit"; it is "which behaviour does the product need", and the answer ships in C11.

So the standard is not "identical to Python". It is: **every behaviour the product needs is implemented in C11, correct,
and proven.** Where Python's behaviour is the right one, we match it and say so. Where it is not, we do better and say that
too. Both are recorded here with the measurement behind them.

**The pipeline is part of the product.** 70 Python tools (14,274 lines) under `tests/watercup` still drive the measurement
-- that is legacy in the toolchain, and it is being retired to C11 the same way the product is. `tools/pop_targets.c` is
the first replacement (see below), and no new Python is written in this repo.

Two rules for editing this page:

1. **Every claim names the measurement that produces it.** No number here without a reproducible command.
2. **A gap stays listed after it is closed**, marked closed, with the commit that closed it. Deleting the history is how
   a project convinces itself it never had the bug.

---

## Where the C is genuinely ahead

These are structural, not stylistic — they hold because the port does not carry an interpreter.

| property | C11 build (the product) | Python (the legacy reference) |
| --- | --- | --- |
| runtime dependency | single static binary (`slermes.exe`, 33 MB, whisper linked in) | Python + venv + ~200 packages |
| startup | no interpreter boot, no import graph | interpreter + module imports |
| concurrency | real threads, no GIL | GIL-bound for pure Python |
| failure mode of a parity claim | a gate fails, or a mutant survives | a test that may not exist |

The last row is the one that matters most: **machine-checked parity**. The sweep compares the C against live Python case by
case; the mutation survey checks that the gates would notice if the C were wrong. Neither has a Python-side equivalent in
this repo.

## What is verified, and how to re-verify it

| claim | number | command |
| --- | --- | --- |
| areas agreeing with live Python | **2,504 of 2,505**, 0 divergences | `./.testbin/sweep.exe --jobs 8` |
| the one exception | `w20_wecomcrypt_8809d5` — random IV, graded by oracle comparison, cannot be byte-keyed | as above, `NEEDS_PYTHON` |
| gates that would notice a defect | **82.9% of 41** meaningful mutants killed, 8-area survey | `tests/watercup/mutate_port.py --areas ... --max 6 --cross --budget 150` |
| mutant survivors triaged | 3 proven equivalent from the source, 1 `free()` leak, 1 sanitizer-only, 1 blocked by the fixture's own JSON layer, 1 absorbed by a null guard | `docs/dev/mutation-testing.md` |
| ported functions behind a gate | **9,436 of 27,849 (34%)** | `docs/dev/coverage-of-the-port.md` |
| ported functions nothing calls | **657** | `docs/dev/dead-port-functions.md` |
| PoP markers pointing at a live Python symbol | **22,647 of 27,011 (84%)** | `tests/watercup/audit_pop_targets.py` |
| markers pointing at nothing | **4,236** — 1,131 at a `.py` that no longer exists, 3,105 at a symbol that file no longer defines | as above; 8 of 8 sampled rows confirmed by hand (`validate_pop_targets.py`) |

The 2,504 areas are the ones that exist. They are not the whole port: 531 of 2,227 port files carry a harness. Any statement
of the form "the port is done" has to answer for the other 1,696 files, and currently cannot.

## Where the C is not yet at parity

These are open, named, and measured. They are listed here rather than in a private worklist because a claim page that hides
its gaps is advertising.

| gap | state | evidence |
| --- | --- | --- |
| `commands_resolve` accepts abbreviations Python rejects (`/sess` → `/sessions`) | **deliberate improvement, UNGATED** — see below | `docs/dev/parity-findings.md` F1 |
| `TurnRetryState` missing 5 live flags, carrying 3 dead ones, no `int` fields | **closed** — all 26 fields modelled, 31-case gate, mutation-proved | `docs/dev/parity-findings.md` F2 |
| 1,696 port files with no gate | open — priority list is ungated files the product actually calls | `docs/dev/coverage-of-the-port.md` |
| 657 dead ported functions | open — wire or report, never delete silently | `docs/dev/dead-port-functions.md` |
| gate-only ports wired to nothing (6 inbound/authority flow files, 0 external callers) | open — legitimate as a porting stage, dishonest if counted as product | `docs/dev/parity-findings.md` |
| `commands.c` (96 handler symbols) cannot be a single-TU harness | open — needs an object-linked area | `docs/dev/parity-findings.md` |

## The annotation is not the port

Every ported function carries a `/* PoP: <c> @ <py file>:<py symbol> */` marker. That marker is a **claim**, and nothing
checked it until `tests/watercup/audit_pop_targets.py` walked all 27,011 of them against the live Python tree.

84% still point at something real. **4,236 do not**: 1,131 name a `.py` file that no longer exists, 3,105 name a file that
exists but no longer defines that symbol. Eight of eight sampled rows were confirmed by hand with anchored patterns.

So the marker count cannot be used as a parity count. It is a to-do list with a third of its entries stale, and it is the
reason this page reports gates (34% of functions) and mutants (82.9% killed) rather than marker totals.


### Toolchain retirement: first C11 tool

`tools/pop_targets.c` (72 KB binary) replaces `tests/watercup/audit_pop_targets.py` +
`validate_pop_targets.py` for the PoP-marker audit: walks `src/` and `lib/`, parses every marker, scans the Python target
for an anchored `def`/`class`/assignment.

| | Python tool | C11 tool |
| --- | --- | --- |
| markers counted | 27,011 | 27,392 |
| resolve to a live symbol | 22,647 (84.0%) | 22,839 (83.8%) |
| missing target file | 1,131 | 1,143 |
| missing symbol | 3,105 | 3,256 |
| runtime | ~11 s | 14.7 s |

**Not yet equivalent, and the Python tool stays until it is.** The C parser accepts 381 markers the Python regex rejects
(different tolerance for trailing tokens), and 850 raw `/* PoP:` occurrences do not parse as markers under either. Until
that delta is reconciled, deleting the Python tool would lose information rather than retire legacy.

What the C11 version already buys: no interpreter, a single 72 KB binary, and no `ast` dependency for a check that only ever
needed anchored text.

## Deliberate improvements over the reference

The standard is 1:1 **or superior**, so a deliberate divergence is allowed — but it has to be named here, argued, and
gated. A divergence nobody wrote down is just drift.

### `/sess` resolves to `/sessions` (superior, ungated)

Python's `resolve_command` is a dictionary lookup: `_COMMAND_LOOKUP.get(name.lower().lstrip("/"))`. Typing `/sess` gets an
unknown-command error. The C additionally accepts a unique prefix, and a unique `<cmd> <args>` form, returning the partial
only when exactly one command matches -- so `/sess` works and `/s` (ambiguous) does not.

Why keep it: it is strictly more forgiving, it cannot resolve to the wrong command (uniqueness is required), and every input
Python accepts still resolves identically. Nothing in the Python tree prefix-resolves for dispatch, so this is an addition
rather than a competing behaviour.

**It is NOT gated, and that is recorded rather than glossed.** `src/hermes_cli/commands.c` cannot be a single-TU harness: the
command table references 96 handler symbols defined across the `cli_cmd_*` modules, so it needs an object-linked area. Until
that exists, this page lists the improvement as unproven, because an ungated claim is exactly what this page is supposed to
prevent.

Status: **superior by inspection, unverified by measurement.** The gate that would prove it is the next piece of work on the
CLI surface.

## The rule this page enforces

A rising count of "ported" functions is not progress. Ported-and-verified is. When the two disagree, the verified number is
the only one that goes on this page.

Concretely: annotations awarded the PoP marker, and a marker is a claim — 657 of them are attached to functions nothing
calls. The gates are what turns a claim into a fact, and only 34% of the port is behind them.

## Dated claims

<!-- CLAIM-TABLE:BEGIN -->
| id | claim | we did it | they did it | caught up | status |
| --- | --- | --- | --- | --- | --- |
| C1 | 2,504 of 2,505 areas agree with live Python; 0 divergences | 2026-11-30 `d487e5a9a2` | — | — | measured |
| C2 | 82.9% of 41 meaningful mutants killed (8-area survey) | 2026-11-30 `8caf1529e2` | — | — | measured |
| C3 | 9,436 of 27,849 ported functions (34%) live in a harnessed file | 2026-11-30 `ee82241322` | — | — | measured |
| C4 | 657 ported functions are called by nothing | 2026-11-30 `91d66b1707` | — | — | measured |
| C5 | commands_resolve accepts unique abbreviations Python rejects (/sess -> /sessions) | 2026-11-30 `b4f25d8763` | 2026-03-16 `46176c8029` | — | ahead by inspection, ungated |
| C6 | TurnRetryState models all 26 Python fields (was 21 bools, drifted both ways) | 2026-11-30 `7d2e8ad7df` | 2026-10-25 `2e30ce41c9` | — | closed, lagged 36d |
| C7 | Six flow ports have zero callers outside their own file (gate-only, not product) | 2026-11-30 `d487e5a9a2` | — | — | measured |
| C8 | 4,236 of 27,011 PoP markers point at a symbol the Python tree no longer defines | 2026-11-30 `faa22b0049` | — | — | measured |

Dates generated from commit SHAs by `tests/watercup/claim_dates.py`; registry in `docs/claims.json`. Last verified: **2026-11-30**.
<!-- CLAIM-TABLE:END -->
