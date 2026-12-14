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

# PoP annotation audit (measured 2026-12-01)

`tests/audit_phantom_pop.py` walks every `PoP: <c_symbol> @ <module>.py:<python_symbol>` comment under `src/`
and asks whether the cited Python file exists in the live reference and still defines that symbol.

Measured against `C:/Users/eman5/hermes-agent` at HEAD, after two parser fixes (bare-filename citations
resolve against the reference directory mirroring the C file's own location; `Class._method` citations check
`def _method(`):

```
PoP comments scanned: 34867
  OK            28197   (80.9%)
  SYMBOL_GONE    3310
  MODULE_GONE    3360
```

## What that means

**19% of the port's annotations point at Python this reference does not have.** The first run reported 3,547
`MODULE_GONE`; the fixes moved it to 3,360 — barely, which is the point: the phantom layer is not a parsing
artefact.

It is also not a handful of renames. The biggest buckets:

- `tools/async_delegation.py`, 71 annotations — absent, and no `AsyncDelegationManager` anywhere in the tree;
- `tools/skills_sync_client.py`, 69 — absent; `tools/` has `skills_guard*.py` and `skills_hub.py` only;
- `tools/voice_mode.py`, 68 and `tools/wake_word.py`, 56 — both absent;
- `tools/browser_launcher.py`, 55 — absent; `tools/` has `browser_session*.py` and `browser_supervisor.py`;
- `plugins/platforms/yuanbao/adapter.py` — the *directory* `plugins/platforms/yuanbao/` exists and is empty.

Distribution of the 6,670 unverifiable rows: `tools/` 2,474, `plugins/` 1,578, `hermes_cli/` 1,117, `agent/`
725, `gateway/` 366. These are features upstream deleted or moved, not files the port mistyped.

## Why it matters more than a gap count

A PoP comment is the only link between a C function and the Python it claims to reproduce, and the area
scanner trusts it. So an annotation against a deleted or never-present symbol:

- marks the area PORTED with no reference to disagree with;
- cannot be measured against this reference, because there is nothing to compare;
- survives every refactor, because nothing ever reads it.

`gateway_short_label` is the concrete case: `hermes_cli/setup.py` exists and contains no
`_gateway_platform_short_label` at all, yet the port ships `setup_gateway_platform_short_label` (an invented
implementation of a function that is gone), a harness, and a twin oracle — three artefacts measuring
nothing.

## Using it

```
python tests/audit_phantom_pop.py                       # counts + first examples
python tests/audit_phantom_pop.py --json out.json       # full row list for triage
```

It reports, it does not fail the build: whether a given row is a rename, an upstream deletion, or a fork
artefact is a judgement call.

## The consequence for the ledger

For an area whose reference symbol is `MODULE_GONE`, "unmeasured" is not laziness and cannot be fixed by
writing an oracle: the honest badge is **DEAD_REFERENCE** — the Python it ports no longer exists. Chasing those
areas against the live tree produces a harness that cannot be graded against anything.

`tools/areas.c` now carries that badge, fed by markers from `tests/mark_dead_reference.py` (which reads this
audit's `--json` and marks an area only when it is unmeasured AND every PoP comment in its sources cites an
absent module — one surviving citation leaves it NOORACLE, because then there is something to grade). Markers
live in `.testbin/dead_reference/`, which is gitignored, so regenerate them after a clone:

```
python tests/audit_phantom_pop.py --json /tmp/pop.json
python tests/mark_dead_reference.py --pop /tmp/pop.json
```

An area already QUARANTINED or measured keeps its stronger badge.

The judgement this audit does *not* make (and should not): whether the port should track upstream deletions at
all, or whether the C implementation should be kept as a superset. That is a product decision, not an
instrument decision.

## Not fixed here

The rows are unclassified; converting them into `DEAD_REFERENCE` badges in `tools/areas.c` needs that decision
first. Runtime is ~86 s; the reference index prunes `.venv`, `node_modules` and `__pycache__` (an unpruned walk
takes over ten minutes and finds nothing but third-party modules).
