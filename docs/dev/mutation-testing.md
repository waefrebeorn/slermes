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

# Mutation testing — measured strength of the area gates

Coverage says which lines run. This says whether the gate would NOTICE a line being wrong. `tests/watercup/mutate_port.py`
injects a fault into the port source, rebuilds, and grades with the area's own oracle: **killed** is evidence, **survived**
is a line the fixture runs and does not care about, **equivalent** is a fault no output comparison can see.

Read every per-area score as a **lower bound**. It measures one inclusion-compiled harness against the mutated source; a
sibling area that links the same object can catch what the owning harness cannot see, which is what `--cross` checks.

## Measured scores

| area | killed | survived | equivalent | note |
|---|---|---|---|---|
| gateway_windows_flow2 | 9 / 10 | 1 | — | survivor is `free(msg)`; escape chain driven to 7/7 by the cases below |
| main_desktop_flow2 | 4 / 6 | 2 | 1 | see equivalences below |
| ws_revive1 | 3 / 6 | — | 2 | `i < 5` -> `!=` equivalent; frees are leaks |
| chat_completion_helpers_flow | — | — | — | per-area survivors mostly caught by `cch_flow` once the object is rebuilt |
| eight-area survey, current | 34 / 41 | 7 | 6 | **82.9%** — working `--cross`, fixed NEG, equivalence classifier, escape cases |
| eight-area survey, first run | 37 / 56 | 19 | 7 | 66.1%; measured with a `--cross` that never ran, so it understated |

## Equivalences proven from the source, not argued

- `i >= count` -> `==` (`tool_result_processing_flow:1480`) — `i` advances by one through the same values, so both arms
  fire on the same iteration. The loop cannot skip past `count`.
- `i < 5` -> `i != 5` (`ws_revive1:2110`) — literal bound, +1 step, identical iteration. The tool now classifies this shape
  itself; `<` -> `<=` on the same loop takes an extra iteration and stays a real mutant.
- `pi < nparts` -> `<=` (`chat_completion_helpers_flow:588`) — the extra iteration reads `json_get(parts, pi) == NULL` and
  the next line is `if (!s) continue;`. The bounds check is absorbed by a null check three tokens away.
- `v->i >= v->n` -> `>` (`main_desktop_flow2:837`) — a value starting at end of input is rejected by both arms with the
  same `Expecting value: line 1 column X` message.

## Cases added because a mutant was real

- **`cron_delivery_preds`** — harness read the top level while bake writes `"in"`, so 19 rows made 2 distinctions. Fixed;
  the body now records six distinct seed answers and thirteen configs.
- **`gateway_windows_flow2`** — the JSON escape chain had seven `||` arms and no case reached any. Ten cases putting each
  escape inside the marker (`\" \\ \/ \b \f \n \r \t \u00e9`) took the chain to 7/7 killed.
- **`main_desktop_flow2`** — the same shape via the install stamp: nine cases with the escape in a non-deciding field
  (`{"updateMechanism": "self", "note": "<escape>"}`), four `||` mutants at line 800 and three at 801 all killed.
- **`codex_event_content` / `cache_point_allowed`** — harnesses passed the port a wrapper instead of the record; twelve and
  eight cases respectively answered a constant before the fix.

## Findings from triaging survivors

- **`update_cmd_flow2:1467` `strcmp(cur, br) != 0` -> `< 0`** — the mutant only differs when `cur` sorts AFTER `br`.
  The fixture's custom-branch case used `"feature"` against `"main"`, and `f < m`, so `< 0` and `!= 0` coincide and the
  mutant was invisible. A branch that sorts after the target (`"release"`, `"zzz-custom"`) discriminates: killed, 4
  mismatches. **String comparisons need a value on each side of the order, not just a value that is different.**
- **`update_cmd_flow2:2711` `tmp = uc2_record_stop(sp, "branch_missing", NULL)` deleted** — survives, and the first two
  explanations were both wrong. The area DOES compare seam calls: every row carries `out.trace`, 150 of 150, six events in
  the sample. The call is invisible because no case ever takes the `if (missing)` branch it lives in. Checking top-level
  record keys called that blind spot "no trace" twice; the trace was nested inside `out` both times.
  Reaching it needs a case where `git rev-parse --verify --quiet origin/<branch>` returns non-zero. Note the scripted seams
  are consumed IN SEQUENCE across the whole fixture run, so such a case cannot be tested standalone -- run one case alone
  and it dies with `unscripted seam: print` because the script cursor never advanced to that point. Build it in fixture
  order and verify with a full bake.
  Done: `apply_parked_branch_guard` case with `git_run[0].returncode = 1` and a scripted `print` reaches the branch. The
  mutant now dies -- but by CRASH (`rc=0xC0000374`, heap corruption), not by a mismatched answer. A kill by crash is a
  kill, and it is worth its own note: the code depends on that assignment resetting `tmp` before the following frees, and
  removing it corrupts the heap rather than producing a wrong value.

## How much of the tree can verify a SIDE EFFECT: every area that needs it

Four attempts at this number, each measuring something adjacent to the question. The last one is the answer.

1. "461 of 2,431" -- read top-level record keys, so `out.trace` was invisible.
2. "1,865 trace-less" -- substring search at every depth, but it counted PURE ports too.
3. "3 areas" -- trace-less and containing a `*_call(` match. All three were false positives: a port entry function named
   `w20_sharedmetr_d8839c_call`, a `tui_transport_set_callback`, and `ts_call(...)`, a local helper that appends to a
   `calls` array which the function RETURNS.
4. **0 areas** -- after checking the three by hand.

    566 areas record a side-effect key (trace/event/log/call/state/print/warn/emit/stdout/stderr, any depth)
  1,865 areas record none, and every one of them is a pure port: no seam calls, side effects returned in the value

So a gate in this tree either compares a trace or has nothing to trace. The structural blind spot I was hunting does not
exist; what exists is a naming pattern that makes a substring search say it does.

`update_cmd_flow2:2711` -- the case that started this -- is in the 566: it records `out.trace`, and its survivor was an
unreached branch, not a missing trace.

## Open items, with the reason each is hard

- `main_desktop_flow2:837` — equivalent, no case will kill it (see above).
- `ws_revive1:2110` `<` -> `<=` — reads one element past a fixed array; only a sanitizer could distinguish it.
- `chat_completion_helpers_flow` per-area survivors — caught by `cch_flow` after an object rebuild; the per-area score
  stays low by construction.
- 44 areas whose harness never names a function its PoP comments claim: `audit_untested_functions.py` is a worklist, and
  dispatcher-style ports (`kpa2_run(io, func, in)`) are reachable through one entry the tool must walk to.

## Operational rules this work produced

1. A restored `.c` is not a restored build: rebuild the OBJECT, and check `mtime(obj) < mtime(src)`.
2. A killed harness can hold its exe and make every relink fail with no undefined symbol. Kill by PID.
3. Check that a mutant IS the mutant — print the mutated line. `NEG` once spliced `if(!(err)) if (err) {`.
4. `line.replace(old, new, 1)` hits the first occurrence: splice at the match column or `e->state > 0` mutates `->`.
5. Rebuilding a `.o` invalidates the recorded key of every area that links it: re-record them.
