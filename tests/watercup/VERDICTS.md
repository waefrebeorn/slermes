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

tests/watercup/record_expected.py  records harness+oracle once per area into .testbin/expected/
tests/watercup/sweep.c (C11)       replays those records natively: MATCH / DIVERGE / NEEDS_PYTHON
tests/watercup/audit_input_echo.py  did the harness rewrite the case before grading it?
tests/watercup/audit_case_breadth.py  how many DISTINCT inputs does a fixture really hold?
tests/watercup/audit_generator_coverage.py  does gen_<area>_cases.py output reach the fixture?
tests/watercup/audit_stale_objects.py  sources newer than the .o a harness links
tests/watercup/repair_fixture_newlines.py  rejoin records written with raw newlines in strings
```

## Replay instead of re-deriving (2,504 areas in 70 s)

An area's answer changes only when the PORT, the ORACLE or the FIXTURE changes. `record_expected.py` runs harness +
oracle once and stores what the harness answered in `.testbin/expected/<area>.expected`, keyed on
`sig=<size:FILETIME>`, `oracle=`, `fixture=` plus `sandbox=`/`volatile=` flags. `sweep.c` re-runs each harness and
compares byte for byte; any key that moved is `NEEDS_PYTHON` and the Python ledger owns it. Measured 2,504 areas:
**70 s (0.028 s/area)** against **336 s warm** and **2,083 s cold** for the Python path.

Three classes cannot be replayed and must defer: output larger than any fixed buffer, nondeterministic output (temp
paths, durations), and clock-bearing output (an `expires_at` epoch is stable within one second, so the recorder re-runs
it after a real 1.2 s sleep to prove it moved). A replayed answer is only ever recorded from a run whose oracle graded
GREEN, so the bytes carry a verdict with them.

## A verdict is not an answer about a question nobody asked

Four checks that gate the gate itself, each of which found real dead coverage:

- `audit_input_echo.py` — the harness echoes the case it graded. If the echo differs from the fixture, the oracle was
  asked about a rewritten question (`is_dm:1` read as 0). No oracle can catch this by construction.
- `audit_case_breadth.py` — 40 cases with 1 distinct input grade one behaviour 40 times.
- `audit_generator_coverage.py` — `auxiliary_client_flow` had a 292-case generator and a 1-case fixture; `context_flow`
  emitted 104 and held 13. Both graded green on a fraction of their own designed inputs.
- `audit_stale_objects.py` — a `src/*.c` newer than its `.o` means every harness linking it grades the OLD code.

## Three audits that ask whether the gate is a gate

Mutation adequacy (`audit_oracle_fields.py`) corrupts the ANSWER and asks whether the oracle notices. Necessary, not
sufficient -- three more questions decide whether a green area means anything:

- **Does the answer depend on the question?** `audit_input_dependence.py` replaces one input field outright and runs the
  harness twice. Measured: of the 617 areas whose output did not move under a gentle tweak, 444 DO depend once the value
  is replaced (a `strip_code_fence` ignores text outside a closed fence, so `"<<<fence>>>_PROBE"` still answers
  "hello" -- the first probe was measuring the probe). 174 stay insensitive; each is a question, not a verdict.
- **Is the port handed its own answer?** `--passthrough` mutates `answer`/`result` and checks whether the output follows
  it. Four areas do: themeb, w10_skillstool_52fa6b, w27_apiservero_1a4ac2_p1, w8_streamjson_4c9aec -- and all four are
  legitimate, which is the finding: the live python is `answer = _ask("theme.apply", ...); return json.loads(answer)`, so
  the harness injects the renderer's reply as an INPUT. A blocking call cannot be graded from argv, and the injected
  reply is the honest way to grade the rest of the function. The rule that keeps this straight: an `answer` field that
  stands in for an out-of-process call is an INPUT, and an audit that cannot tell the two apart must say "review", not
  "defect".
- **Does the gated function reach the product?** `audit_links_product.py` asks whether each area's function name exists
  in slermes.exe, matching by suffix because a ported `_normalize_git_bash_path` is C `wo_normalize_git_bash_path`.
  Measured: 2,354 areas name at least one function the shipped binary contains, 52 name none (inlining or a missing
  caller -- a question, not a defect), 98 name no function at all (constants and table dumps).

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

## Two classifications that are not weaknesses

- **`CONSTANT_CONTRACT`** — a single-case area whose port takes no argument (`cn_*`: `{"func":"constants","out":{...}}`).
  One case IS the whole contract. 73 of the 74 single-case areas are these; reporting them as `TOO_FEW` buried the one
  that was genuinely under-covered.
- **A declared raise** — the C side cannot "not answer", so a case whose live Python raises carries
  `{"__raise__": "<TypeName>"}` and the oracle compares the exception TYPE. Before this, every raising case was an
  automatic mismatch and no port could ever be right about it.

## The one rule about the toolchain

`make` must use the winlibs gcc (`C:/winlibs/mingw64/bin/gcc.exe`). msys2's gcc cannot build this tree at all:
`hermes_win32.h` defines `strndup` and msys2's `string.h` already declares it. An object that fails to rebuild is not
an error you see — it is the OLD object being linked, which is how a source edit looks inert for three bakes in a row.
`audit_stale_objects.py` exists to make that visible.
