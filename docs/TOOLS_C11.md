# Workflow tools: C11 only

Standing order: every Slermes workflow tool is C11 — builds, watercups, flows.
This file is the measured inventory and the port order, not a wish list.

## The one legitimate Python boundary

`tests/watercup/twin_server.py` and `tests/watercup/watercup_twin_runtime.py`
(579 lines together) **must** run Python: their job is to import the quarry module
and return its answer. They are the interface to Python, not tooling written in it.
Everything else on this page can and should be C11.

## Measured inventory (lines of Python)

| area | files | lines | what it is |
|---|---|---|---|
| `tests/watercup/` | 78 | ~16,000 | gates tooling: runners, audits, repairers |
| `tools/` | 9 | ~4,000 | parity map/triage, plus quarantine ports (`wake_word`, `tts_text_normalize`, `skills_sync_client`) that are *products*, not tools |
| `scripts/` | 229 | 40,667 | build/release; most are not on the parity path |

The parity path proper is `tests/watercup/` plus `tools/parity_map.py` and
`tools/parity_triage.py`.

## Already C11

- `tests/watercup/wc_fast.c` — the runner (twins in bulk, harnesses, verdicts)
- `tests/watercup/wc_refixture.c` — finds inputs that make a gate's answer move
- `tests/watercup/wc_fast.c` also owns the classifiers: `PY TARGET GONE`,
  `GATE DEFECT`, `NON-DISCRIMINATING`, `PORT BLIND`, `TWIN BLIND`

## Port order (highest value first)

1. **`wc_run.py` (2,131)** — the last Python on the hot path. `wc_fast` already
   covers its bulk use; the residue is `--gate-file` single-gate runs and the
   report formatting. Port the reporting first, then retire the rest.
2. **The audit family (~35 files, ~4,000 lines)** — `audit_input_dependence`,
   `audit_precomputed_ports`, `audit_descriptive_printf_stubs`,
   `audit_sentinel_with_existing_port`, `audit_harness_arity`,
   `audit_input_echo`, `audit_stale_objects`, `audit_generator_coverage`… Each is
   text/JSON analysis over gates or sources: no Python semantics required, all
   pure C11 candidates. They are also the instruments that classify the fleet, so
   they are the ones that must be fast.
3. **Repairers: `repair_fixtures`, `repair_fixture_newlines`, `regen_twins`,
   `fix_all_gates`, `fix_ported_gates`, `update_ported_gates`,
   `consolidate_duplicate_gates`** — JSON rewriting with rules; mechanical.
4. **`ledger.py`, `object_manifest.py`, `check_stale_objects.py`,
   `port_freshness.py`** — bookkeeping over object files and manifests.
5. `tools/parity_map.py`, `tools/parity_triage.py` — the census; reads the quarry
   with `ast`, so it needs an AST-lite pass in C11 or a grep-based substitute.

## Rule

A tool is not ported by rewriting it in C11 syntax: it is ported when its output
matches the Python tool's output on the same inputs, recorded, and the Python file
is deleted in the same commit. Otherwise there are two tools and no truth.
