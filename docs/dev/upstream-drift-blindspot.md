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

# Why the green sweep could not see upstream drift

A 12-day upstream pull changed Python's behaviour in 367 areas. The sweep reported

    MATCH=2504 DIVERGE=0 NEEDS_PYTHON=1

before the pull, immediately after it, and again after a forced `record_expected.py --force` over all 2,505 areas. Three
runs, same numbers, while the reference underneath had changed. That is not stability; it is a frozen reference.

## The chain, as measured

| step | what it reads | can it move when upstream moves? |
| --- | --- | --- |
| `tests/fixtures/*.jsonl` (`out` field) | Python, but only when written | **no** -- baked once, then fixed |
| `record_expected.py --force` | the fixture's baked `out` | **no** -- re-signs and re-grades, does not re-derive |
| `sweep.exe` | the `.expected` rows, derived from the fixture | **no** |
| `bake_all_oracles.py --write` | live Python | **yes** -- the only step that re-derives |

So the only command that re-targets the suite at current upstream is the one nobody was running after a pull.
`sync-upstream.sh` ends with "every gate now targets the new upstream Python" -- that sentence was wrong unless the fixtures
are re-baked.

## What the drift actually looks like

One case from `account_usage_nous_flow2` (42 mismatching cases in that area):

    our C            "(or run /topup)"
    current Python   "(or run /billing topup)"

Upstream renamed the hint. Nothing in the pipeline noticed, because the fixture still carried the old text and the sweep
compared the C against the fixture.

## After the pull

    graded: 2505 green -> 2138 green, 367 red
    areas whose recorded ANSWERS changed: 1 of 2505
    areas whose ORACLE now disagrees with the fixture: 367

The 367 are real disagreements between the C and current Python. They were invisible because they are stored in the
fixture's `out`, not recomputed.

## The rule this establishes

A pull is not complete when `git` says fast-forward. It is complete when `bake_all_oracles.py --write` has re-derived every
fixture against the new Python and the sweep has been re-run. Anything less measures the old reference and calls it parity.

## The order that actually works

`scripts/rebaseline.sh` runs it, and refuses to start while a bake/record/oracle process is live:

    1. bake_all_oracles.py --write     fixtures[*].out <- live Python   (only step that reads Python)
    2. record_expected.py --force      .expected       <- fixtures
    3. sweep.exe                       C              <- .expected

Run out of order and the pipeline lies in two different ways, both observed today:

| order mistake | what you see | why |
| --- | --- | --- |
| record, then bake | green, stale | expectations were built from the old fixtures |
| sweep before record | `MATCH=0 NEEDS_PYTHON=2505` in ~1 s | re-baking invalidated every `.expected` key |

## Cache trap on the way

Even with the source fixed, a harness can keep emitting the old string: the baked `.exe` is served from cache while the
`.o` it links predates the edit. Deleting `.testbin/bake_all/<area>.exe` **and** `<area>.exe.key` forces the re-link.
Verified on `account_usage_nous_flow2`: source correct, object correct, binary still wrong until both cache files went.
