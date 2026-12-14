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

# Gap triage — what the fleet numbers actually mean

Measured on the current tree. Every number here comes from reading `gate.json` + `harness.c` across
`tests/watercup/gates/` (22,622 dirs), not from a summary table.

## The three classes

| class | count | what it means |
|---|---|---|
| real harness + `REAL_GAP` | **100** | the gate can reach the port; this is the actual porting backlog |
| sentinel harness (`gap_sentinel`) | 8,619 | harness returns a constant; the C side cannot vary with the fixture — proved nothing, ever |
| everything else | — | PORTED / STUB / DEAD_PATH / DUPLICATE, untouched by this pass |

`gap_sentinel` is a helper that returns a constant, so a gate built on it produces one cup per side no matter
how good the fixtures are. Those 8,619 were sitting in the ledger as `REAL_GAP`, inflating the "8.7k gaps"
number by two orders of magnitude. They are now `UNMEASURED` with the cause named in each note.

**Corollary, learned the hard way:** "PORT BLIND" and "UNMEASURED" are different diagnoses and must not be
conflated. A sentinel harness reports PORT BLIND too — same symptom, opposite fix. Check the harness before
concluding anything about the port.

## The 100 — triaged by module

`tools/fuzzy_match.py` 7, `hermes_cli/browser_connect.py` 7, `agent/display.py` 5, `gateway/run.py` 5,
`gateway/platforms/base.py` 4, `agent/learning_graph.py` 4, rest spread thin.

## Fuzzy cluster — the five failure shapes found in one batch run

Running all 7 `fuzzy_match` gates together (`tests/watercup/build`, one batch, ~5 min) produced five
*separate* defects, which is why "the fuzzy gates are red" was never one problem:

1. **PORT BLIND** — `fuzzy_match_detect_escape_drift` (C answered one cup for 5 inputs).
2. **PORT BLIND** — `fuzzy_match_reindent_replacement` (twin: 4 distinct cups, C: 1).
3. **HARNESS CRASH `bad input: hello`** — `fuzzy_match_find_closest_lines`,
   `fuzzy_match_strategy_trimmed_boundary`: the fixtures are still the literal stub pair `hello`/`world`,
   so the harness rejects them. Fixture job, not a port job.
4. **HARNESS ARITY 0 cups for 5 inputs** — `fuzzy_match_strategy_block_anchor`: `WCUP_BEGIN`/`WCUP_END`
   placed outside the per-input loop.
5. **no verdict** — `fuzzy_match_map_normalized_positions`, `fuzzy_strategy_ladder`: they ran without
   emitting a MATCH/MISMATCH line, so their harness prints must be inspected before anything is concluded.

## Working order

Fix in this order, because each step de-risks the next:

1. Fixture-only gates (class 3) — cheapest, no port change.
2. Arity/cups gates (class 4) — harness bug, mechanical.
3. PORT BLIND gates (classes 1, 2) — read the C body **first**: if the leaf routes through
   `uc_call("name", …)`, no standalone harness can drive it and the fix is a native leaf, not a fixture.
4. Gates with no verdict (class 5) — look at harness output before assuming the port is at fault.

## The reference for harness shape

`tests/watercup/gates/agent_auxiliary_client_py___compat_model/` and
`.../hermes_cli_update_cmd_py___looks_like_desktop_control_plane/` are the pattern: base64 fixture in, a real
call out, `WCUP_BEGIN`/`WCUP_END` **inside** the per-input loop, and a cup that is the port's own answer.
