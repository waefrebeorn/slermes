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
