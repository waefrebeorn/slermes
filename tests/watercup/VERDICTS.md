# Verdict taxonomy and workflow

This file is the authority on what a gate result *means*. It exists because the tree contained 36,554 `PoP:`
annotations against 2,515 executable oracles, and an annotation is not evidence. Every area carries exactly one
verdict, and only one of them counts as parity.

## The seven verdicts

| verdict | meaning | how it is established |
|---|---|---|
| `MEASURED_MATCH` | C agrees with live Python on every case of a baked fixture | `oracle_<area>.py` exits 0 over the C-produced fixture |
| `MEASURED_DIVERGENT` | they disagree | oracle exits non-zero; `reason` carries the first differing trace path |
| `NON_DISCRIMINATING` | the gate cannot see a bug in the port | mutation probe: every injected fault survives |
| `FAKE_PORT` | the port reads the expected answer out of its own argument | structural scan of the port body (`arg[0] == '1'`, tab-encoded echo) |
| `DEAD_PATH` | the gate names a `py_module` that is not on disk | filesystem check at gate time |
| `UNMEASURABLE` | no fixture/harness, or behaviour unreachable from argv | recorded with the reason, never counted as green |
| `BUILD_FAIL` | the measuring device failed, not the port | non-zero build, empty output, or case count changed |

Two rules that generated most of the false results in this tree:

1. **`BUILD_FAIL` is not a verdict about the port.** Five separate "divergences" turned out to be my own harness
   stubbing a symbol the repo defines, and one "crash" was my own link line. A measuring device that is broken
   produces evidence of nothing.
2. **Green is not enough.** A gate whose fixture never reaches a branch cannot see that branch. Mutation adequacy is
   the only cheap way to check that a gate bites; `NON_DISCRIMINATING` exists for the case where it does not.

## Tools

```
tests/watercup/ledger.py           verdict ledger + incremental, parallel runner
tests/watercup/mutation_probe.py   mutation adequacy: does this gate bite?
tests/bake_all_oracles.py          builds each harness and bakes real C output into the fixture
tests/watercup/audit_precomputed_ports.py   census of FAKE_PORT-shaped bodies
tests/watercup/audit_descriptive_printf_stubs.py  census of print-only stubs
```

## Workflow, with the measured cost of each step

```bash
# measure a slice; areas already green AND unchanged are skipped
python tests/watercup/ledger.py --limit 200 --jobs 8

# re-measure one area regardless of cache
python tests/watercup/ledger.py --only main_desktop_flow2 --force

# current view
python tests/watercup/ledger.py --report

# adequacy sample: inject faults and see which the gate catches
python tests/watercup/mutation_probe.py --limit 24 --mutants 6
```

Measured on this box (12 cores): 3.04 s/area serial, 1.23 s/area at 4 jobs, 0.87 s/area at 20 jobs, and 0.02 s/area
when the cache is warm. Compilation is ~91% of wall time, so parallelism is the only lever that matters at this
scale — `--jobs 8` is the practical default.

## Cache correctness

The ledger key is a sha256 over everything the verdict depends on: the fixture, the harness, the oracle, the baker,
this runner, the include-flag list, and every `extra_src` object the gate links. Change any of them and the area is
re-measured. A cache that omits one input silently re-certifies stale work — the same failure mode as an annotation
that claims parity.

## Three harness shapes, and why the third one hid 1,925 areas

Resolving "which C file is under test" from a harness is not a single rule:

1. `#include "agent/<area>.c"` — inclusion compile; the port file is named outright.
2. `#include "<prefix>_<area>.h"` — the `.c` is linked as a separate object and **need not share the name**:
   `appquote` → `src/tools/approval_quoted_newlines.c`, `appdetect` → `approval_detection.c`,
   `apid` → `api_server_response_identity.c`. The `include/noc_*.h` family (1,925 headers) is prototypes only, so
   filename matching finds nothing and every one of those areas reads as UNMEASURABLE.
3. Neither include names a source — fall back to the area name.

Shape 2 is resolved by asking the **symbol index**: read the header's declared prototypes and look up the first one
in `.testbin/bake_all/symindex.json`, then map the defining `.o` back to its `.c`. Before this, 23 of 30 probed areas
were UNMEASURABLE; the resolver now finds all six spot-checked areas including four from the `noc_` family.

## What is deliberately not automated

- Deciding whether a divergence is a C defect or a Python-side impurity. The runner reports; a human (or the agent)
  reads the trace. 16 gate classes cannot be driven from argv at all (class methods/properties, `self`-bound
  methods, argparse over `sys.argv`, stdin/stdout printers, FS/network/`SSLContext`, subprocess probes) and are
  `UNMEASURABLE` until a different harness form exists.
- Publishing a single "parity %". No aggregate is honest here: the annotations, the gate count and the measured set
  measure different things. Report per verdict.
