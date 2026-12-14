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

# Area registry: badges in C11

`tools/areas.c` joins the four artefacts that make a gate area and stamps a badge. One binary, no interpreter.

    ./.testbin/areas.exe --scan --write-index .testbin/areas.tsv   # authoritative, walks everything
    ./.testbin/areas.exe --from-index .testbin/areas.tsv           # one file read
    ./.testbin/areas.exe --badge RED                                # list a subset
    ./.testbin/areas.exe --counts --scan                            # add case/row counts (slow)

## Measured, 2026-11-30

| mode | time | note |
| --- | --- | --- |
| `--scan` | 288 ms | walks 2,843 areas and opens every `.expected` header |
| `--from-index` | **20 ms** | one file read; 14x faster than rescanning |
| Python doing the same opens | 265 ms | so the C scan is **not** faster than Python at that job |

The speed does not come from the language. It comes from not opening 2,843 files per invocation. A C rewrite of an I/O-bound
driver buys nothing; a C rewrite plus an index buys 14x.

## The badge census it produced

    areas=2843  STALE=1  GREEN=2140  RED=364  HARNESS=14  NOORACLE=321  ORACLE_ONLY=3

- **NOORACLE=321** -- a harness with no `oracle_<area>.py` of its own name. **That is a fact about naming, not about
  gradeability.** Checked before publishing: `account_usage` is badged NOORACLE, and `oracle_account_usage_flow2.py` and
  `oracle_account_usage_nous_flow2.py` both exist and mention it. Whether one of them grades `t_port_account_usage.exe`
  cannot be inferred from file names, and this registry does not guess. The worklist item is concrete either way: give the
  area an `oracle_<area>.py`, or confirm which shared oracle owns it and record that mapping somewhere the registry can read.
- **HARNESS=14** -- harness present, nothing recorded yet.
- **STALE=1** -- a fixture newer than its expected: the recorded verdict describes inputs that no longer exist.
- **ORACLE_ONLY=3** -- an oracle with no harness to grade.

Badges are computed from file evidence only, so adding an area needs no registration step: drop the fixture, the harness and
the oracle in place and the area appears with the right badge on the next scan.
