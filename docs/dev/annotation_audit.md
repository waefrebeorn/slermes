# PoP annotation audit (measured 2026-12-01)

`tests/audit_phantom_pop.py` walks every `PoP: <c_symbol> @ <module>.py:<python_symbol>` comment under `src/`
and asks whether the cited Python file exists in the live reference and still defines that symbol.

Measured against `C:/Users/eman5/hermes-agent` at HEAD:

```
PoP comments scanned: 34867
  OK            28009
  SYMBOL_GONE    3311
  MODULE_GONE    3547
```

## What that means

Around **18% of the port's annotations cite a Python symbol that is not in this reference tree at all.**
3,547 of them name a file that does not exist (`agent/gemini_native_adapter.py`,
`agent/gemini_long_decode.py`, most of `tools/` and `plugins/platforms/*`); another ~2,650 name a file that
exists but defines no such symbol.

A sample of 20 `SYMBOL_GONE` rows checked with `importlib` + `hasattr` (the definitive test, but too slow to
run over all 34,867): **16 absent, 4 present** — so the text heuristic has roughly a 20% false-positive
rate, and the real phantom count is a little under the raw `SYMBOL_GONE` figure.

The concentration is not noise: `tools/` (1,481) and `plugins/` (1,415) hold most of the missing modules,
which is the shape of a fork or an older tree, not of a handful of renames. The stale `tests/sta_oracle_*.py`
twins point at exactly such a tree — `/home/wubu/hermes-agent-dev`, a path this machine does not have — and
117 of the 401 of them hardcode it.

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
artefact is a judgement call. The honest default for an area whose reference symbol is `MODULE_GONE` is that
the area is **unmeasurable against this reference**, not green.

## Not fixed here

The audit is an instrument, not a cleanup. The rows are unclassified; converting them into
`QUARANTINED`/`PHANTOM` badges in `tools/areas.c` would need a per-row decision about which reference the
port is meant to track, which is the user's call.
