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

# Slermes port workflow — the canonical loop

Every rule here exists because its absence cost measurable time. Numbers in brackets are the
incident that produced the rule; do not re-litigate them.

## 1. The unit of work is a dependency-consistent BATCH

Literature: Chand et al., *DepWareTrans* (ASE'26, arXiv 2608.14128) shows file-level translation
fails at repository scale precisely because inter-file dependencies make local success meaningless;
the unit of translation has to be a dependency-closed batch. Zhang et al. (arXiv 2412.08035) shows
function-level fragments translate well only when each fragment gets a LOCALIZED check.

So:

- A batch = one C module plus every Python function in its dependency closure, ported in ONE edit
  pass. `agent/model_metadata.py` + `agent/context_pin.py` is a batch. "one function, one build"
  is not.
- Never start a batch whose closure reaches a module that is still `BUILD FAIL`.
- Do not mix unrelated modules in a batch; the gate run reports per gate, and a mixed batch hides
  which change broke what.

## 2. Probe first, certify second

- Iterating costs: compile probe against the `.o` ≈ 2 s; full gate ≈ 3–6 min; full build ≈ 4–5 min.
- Therefore: NEVER edit → build → gate to learn something. Write a probe that calls the C function
  and prints its output, run BOTH SIDES on one fixture, look at the raw texts, fix, repeat.
- `make wc-probe F=<function> D=<fixture>` is the entry point.
- Only when the probe agrees on every fixture do you spend a build+gate cycle to certify.

Corollary that has bitten twice: a probe linked from SOURCE is a different binary from a gate linked
from the ARCHIVE. If the probe is right and the gate is wrong, the archive is stale — see §9.

## 3. One build per batch, one gate run per batch

- `make wc-batch GATES="a b c ..."` runs many gates in one invocation and prints one verdict.
- A gate run with 20 gates costs about the same as 2 gates, because the archive is built once and the
  per-gate exe link dominates.

## 4. Type-compatibility check before any gate

Zhang et al.'s "type-compatibility" step: check the ported function against its declared signature
BEFORE dynamic testing, because a signature mismatch wastes an entire test cycle.

- Every ported function is declared in a header; `make wc-doctor` fails the batch if a gate's
  `c_fn` is not declared in any header, or if a header declares a function no object defines.
- A C API need not mirror the Python signature; the HARNESS adapts. But the QUESTION must match:
  same named arguments, same real types (a `bool` fixture must not be passed as `128000`).

## 5. Feature mapping is a written table, not folklore

Zhang et al. call this "feature mapping": predefined rules for source features with no direct target
mapping. Ours lives in `docs/PY2C_FEATURE_MAP.md`. Adding a rule there is part of the port; a rule
discovered during a fix and left only in the commit message is lost.

## 6. Classification is a claim, not a score

- `PORTED` means: a gate compares this C function against the LIVE Python reference, the fixtures
  discriminate, and every cup matches. Nothing else.
- An annotation (`/* PoP: ... */`) is NOT a port and NOT parity. Never count or report annotation
  totals as progress.
- A gate that names a function the reference does not contain is DEBRIS: delete it, do not fix it.
- A gate whose fixtures all produce one cup measures nothing: it is `NON_DISCRIMINATING`, and it is
  a defect in the gate, not a success.
- Promote to `PORTED` only in the same commit that shows the green run, and name the run in the
  message.

## 7. Measurement defects are fixed FIRST, and they are not "the port being wrong"

If C and Python disagree, decide WHICH SIDE is measuring:

1. Re-read the reference function. Does the fixture even reach the line in question?
2. Print the raw C text and the raw Python object on the SAME fixture. Never compare cups to guess.
3. If the C side answers ONE cup for all inputs, suspect the harness (path, mkdir, file encoding,
   emitter) before the port.

Three incidents, all measurement, all fixed in the harness: a leaf directory never created; a temp
path built from `$TEMP` that a native exe cannot open; an `emit()` that formatted numbers into a
buffer and never copied it out.

## 8. Gate the SIDE EFFECT, not just the answer

A port that answers `False` forever while never deleting the cache entry passes every boolean
fixture. Cups therefore include the observable side effect (cache size, file contents, record count,
`len=` in the cup). Mutate the constant/clock through a seam so the branch is reachable at all.

## 9. Environment invariants (this box) — check before believing any result

- Gates link `tests/watercup/build/_all_objects.a`. `wc_run.py` rebuilds it ONLY when a member is
  newer, and it IGNORES `ar`'s exit status.
- The archive stores members under ABSOLUTE paths. `ar r` with a RELATIVE path adds a DUPLICATE
  member and ld takes the stale one. `make wc-doctor` checks for duplicates and for archive/object
  age inversion.
- Do not build temp paths from `$TEMP`: it is exported as `/tmp`, unopenable by native Windows exes.
- `VAR=value cmd` prefixes are stripped on this host; export inside a child shell instead.
- Gate names must be verified with `ls -d` before running; unknown names abort the whole run.

## 10. The loop, in ten lines

1. Pick a batch by dependency closure, prefer reachable code (`slermes.exe` really runs it).
2. Read the reference functions; write the C for the WHOLE batch.
3. `make` once.
4. Probe each function against live Python on 2–3 fixtures; fix until raw outputs agree.
5. Write/extend gates only for what the probes proved.
6. `make wc-batch GATES="..."` once.
7. Fix the HARNESS if the shape of the output says "measuring", not "port".
8. Commit: batch, gates, green run, and any new feature-map rule, together.
9. Sequester every non-obvious lesson into the skill the same day.
10. Next batch. Do not polish a single fixture.

## Sources

- S. Chand et al., *DepWareTrans: Dependency-Aware Incremental Repository Migration across
  Co-executable Languages*, ASE'26 — arXiv:2608.14128.
- H. Zhang et al., *Scalable, Validated Code Translation of Entire Projects using Large Language
  Models*, arXiv:2412.08035 — feature mapping + type-compatibility.
- SmartOracle, arXiv:2601.15074 — differential-oracle noise is a first-class cost, not an accident.
