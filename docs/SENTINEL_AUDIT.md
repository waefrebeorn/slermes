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

# Gap-sentinel audit

A "gap sentinel" is a gate whose harness returns the literal function name for every input and whose header says
`No C port exists - this is a REAL_GAP function`.

| bucket | gates |
|---|---|
| gates with a gap-sentinel harness | 13,724 |
| sentinels whose named symbol is defined somewhere in `src/` | 1,516 |
| sentinels with PoP-proven provenance (`PoP: sym @ module:fn`) | 1,160 |
| sentinels convertible on shape alone (one string param, char*/int/bool/long) | 217 |

For the 1,160 proven entries the sentinel's claim is false: the function exists, carries a PoP comment naming the exact
Python target, and the gate still reports a guaranteed mismatch.

## Why they cannot be converted mechanically

All 217 shape-compatible sentinels were converted to call the real C symbol and run. Result: zero greens, and the
failure modes say why:

* `AttributeError: 'str' object has no attribute 'state'`
* `AttributeError: 'str' object has no attribute '_format_tools_for_system_message'`
* `TypeError: int() argument must be a string, bytes-like object or a real number`

The C entry points take an **encoded** argument (a tab-joined record, a packed struct, a handle), not the semantic
parameter LIVE takes. Feeding them a raw fixture reads nonsense on the C side and raises on the Python side. A sentinel
converted this way still can never pass -- it merely fails for a different reason.

Converting the 1,160 needs a per-function contract: what the C entry point encodes, and a harness that decodes it from a
JSON fixture. That is the same work as porting the function; the sentinel only marks where it is missing, and must stop
claiming the code is missing when it isn't.

## Tooling fact

The Python cup object has **only `valstr`** (no `valint`). Integer results must be rendered as text on BOTH sides or the
cups can never be equal -- a whole class of "mismatch" was produced by comparing a WCUP_VALINT cup with a valstr one.

## CORRECTION (same session, measured after the paragraph above)

The paragraph claiming an integer-encoding class of mismatch is WRONG and is corrected here in place rather than
deleted. `WCUP_VALINT` is a compatibility macro (`watercup.h:120`) that formats the value with `snprintf("%lld")` and
calls `wcup_valstr` -- so an integer result already carves the same cup as the Python side. `watercup_py.valstr` likewise
folds `true`/`false` (any case) to `1`/`0`, so a C `1` and a Python `True` agree.

Consequence: the "C=e8ab2b5f PY=0c1b6d89" style mismatches seen while testing the 217 conversions were NOT encoding
artefacts. They are behavioural or contract differences, which makes the per-function-contract conclusion above stronger,
not weaker.

## CORRECTION 2 (same session): "PoP-proven" overcounts

The 1,160 figure above counts sentinels whose gate.json target appears in SOME `PoP: sym @ module:fn` comment. Checking
whether the C symbol's NAME corresponds to the Python function splits it:

| bucket | count |
|---|---|
| C symbol name matches the python name | 1,049 |
| PoP comment points at an unrelated symbol | 111 |

Examples of the second bucket: `hermes_cli/config.py:redact_key` is claimed by `cmd_status`; `hermes_cli/setup.py:setup_tools`
by `cmd_setup`; `hermes_cli/commands.py:resolve_command` by `cmd_commands`. Those PoP comments are not evidence of a port --
they attach one Python name to an unrelated C function. That is a distinct defect class from "sentinel lies about coverage",
and it means a PoP comment can never be taken as proof on its own.

The work queue for the name-consistent 1,049 is `docs/SENTINEL_QUEUE.md`, with the 111 mislabelled ones listed separately so
their PoP comments get fixed rather than trusted.
