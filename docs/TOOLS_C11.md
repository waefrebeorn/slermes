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

# Workflow tools: C11 only

Standing order: every Slermes workflow tool is C11 — builds, watercups, flows.
This file is the measured inventory and the port order, not a wish list.

## The one legitimate Python boundary

`tests/watercup/twin_server.py` and `tests/watercup/watercup_twin_runtime.py`
(579 lines together) **must** run Python: their job is to import the quarry module
and return its answer. They are the interface to Python, not tooling written in it.
Everything else on this page can and should be C11.

## The quarantine ports (products, not tools)

Python files with a C counterpart and an oracle that compares the two are the *reference
under test*, exactly like the twins: `tools/tts_text_normalize.py` → `src/tools/tts_text_normalize.c`,
`wake_word.py`, `skills_sync_client.py`, `working_diff.py`, `approval.py`,
`audio_container.py`, `computer_use/browser_route.py`, `environments/vercel_sandbox.py`.
Deleting those deletes the reference, not the tool.

## Removed (2026-12-03)

| file | replaced by |
|---|---|
| `tools/parity_map.py` | `tools/wc_census.c --pop` |
| `tools/parity_triage.py` | folded into the census: `--pop` classes plus the gate TSV |
| `tools/rewire_sentinels.py` | retired; harness rewiring now runs off the census TSV |
| `tests/watercup/audit_harness_arity.py` | `wc_census --arity --prefix port__` |
| `tests/watercup/audit_stub_shadow.py` | `wc_stub_shadow` |
| `tests/watercup/audit_harness_buffers.py` | `wc_buffers` |
| `tests/watercup/audit_descriptive_printf_stubs.py` | `wc_printf_stubs` |
| `tests/watercup/detect_nondeterminism.py` | `wc_nondet` |
| `tests/watercup/audit_dispatch_keys.py` | `wc_dispatch` |
| `tests/watercup/audit_stale_objects.py` | `wc_stale` |
| `tests/watercup/audit_case_breadth.py` | `wc_breadth` |
| `tests/watercup/audit_noc_headers.py` | `wc_noc` |
| `tests/watercup/audit_double_encoded.py` | `wc_double` |

`wc_audits` runs the whole audit fleet with a wall-clock cap and reports `OK` / `CRASH` /
`TIMEOUT` / `RC<n>` per script. It exists because nothing was watching the instruments: two of the
three audits replaced above had never once produced a census on this tree, their `AttributeError` on
a `null` fixture line having been mistaken for a finding nobody had asked for.

Two things it learned the hard way, both now in its header and its output:

- **The audits are not read-only.** A full fleet run rewrote 380 files under `tests/fixtures` — 180
  insertions and 180 deletions in a single `.jsonl` — because several audits refixture the areas
  they examine. `git checkout -- tests/fixtures` restored them; the run now prints
  `tree: N tracked path(s) changed by this run` so the damage is never silent.
- **`system()` is not a safe way to spawn here.** cmd.exe rejected a perfectly well-formed command
  line with "The filename, directory name, or volume label syntax is incorrect." on every script;
  the child is now spawned with `CreateProcess` and its stdout handle is the log file.

`lib/libdb/` does hold the SQLite amalgamation (`sqlite3.h` + 9 MB `sqlite3.c`), so a gate that must
link a SQLite-using source needs `-I lib/libdb`; the `hosted_rooms` gate avoided that entirely by
splitting the row transforms into a file that needs only libjson.

`wc_double` finds fields whose value is a STRING that itself parses to an object or array — the
case where a fixture hands the port JSON *text* and both sides silently answer a default.
`cron_delivery_preds` carried `"cfg": "{\"cron\":...}"`, so `notify: false` graded as enabled and
the predicate was never tested.

Like `wc_breadth`, the Python version crashes on this tree (`rec.items()` on a `null` line) and
had never run. First real census:

```
kanban_cli_flow             184/203 rows  in.seams.json.dumps x184, in.raw x1
discord_adapter_flow14      106/106 rows  in.io.json_dumps x106
commands_flow3               38/ 91 rows  in.registry[0].args_hint x38, ...
241 area(s) hold JSON text inside a field
227 fixture line(s) were not JSON objects and were skipped
```

The top hits are seam scripts (`in.seams.json.dumps`), which are deliberate text payloads rather
than mistakes — the tool reports for review and does not judge, because it cannot tell the two
apart. It is the density that matters: 184 of 203 rows in one area is worth a look.

The JSON reader it needed is now `tools/wc_json.h` — one parser, individually allocated nodes,
strings kept verbatim — instead of a third private copy.

`wc_noc` reads `build/.dupes_symbols.json` and asks which `include/noc_*.h` prototypes nothing in
the tree defines (not `static inline`, not supplied by a `#define`). Identical finding, including
the name list:

```
noc_w14_delegation_58ac47.h   2/6 unresolved  w14_delegation_58ac47_validate_output, w14_delegation_58ac47__default_validate_output
1 header(s) with unresolved declarations; 2 of 8099 prototypes have no definition
```

The C run says `2 of 8097` prototypes: two declarations in the tree's 8,097 lines Python's regex
counts and this scanner does not. The header, the dead names and the counts per header agree; the
two-prototype delta is recorded rather than rounded away.

`wc_breadth` asks how many DISTINCT inputs each fixture really contains — 40 cases over one input
grades one behaviour 40 times. The Python audit could not answer it on this tree at all: it died
with `AttributeError: 'NoneType' object has no attribute 'get'` on the first fixture line that is
`null`, so it has never produced a census here. The C version counts those lines and carries on.

First real census (2026-12-03):

```
billing_pure           30 cases, 1 distinct input, 0 funcs
skill_provenance       29        7                0
w10_promptturn_a4cf0e  23        8                3
cron_delivery_preds    19        7                0
4 area(s) where fewer than half the cases are distinct inputs
227 fixture line(s) were not JSON objects and were skipped
```

`billing_pure` is the pure case: thirty cases, one input, no `func` — the fixture grades the same
question thirty times and any verdict from it is one datum wearing thirty hats.

`wc_stale` compares each `.o` with its `.c` mtime and lists sources newer than the object a
harness links — the case where a fix looks inert because bake_all keeps grading the old code.
Its first run found one, and rebuilt it:

```
src\agent\insights_ports.c   301024 s stale
```

After `fast.sh obj src/agent/insights_ports.c`: `0 object(s) older than their source`.

That rebuild also produced a lesson worth keeping: touching a gate's `inputs_alt.json` shifts the
neighbour pairing the generated harnesses rely on, and `_bar_chart` — green at `MATCH REFUSED2`
with its own fixture — went red under my replacement fixture. Restoring the file restored the
verdict. A fixture is not a free parameter.

`wc_dispatch` runs a harness, collects every JSON key in the emitted lines at every depth, and
compares them with the keys its oracle reads — the class where `turn_summary`'s oracle dispatched
on `family` that no line carried, so no branch ran and it printed "8 cases, 0 mismatches" while
the ledger called it MEASURED_MATCH. Same counts as the Python tool on the first 40 areas:

```
DEAD_DISPATCH=0, ECHO_GAP=0, INERT_BRANCH=0, MISSING_KEYS=9, OK=21, SKIP=10
```

One difference, by design: when an area has no built exe, the Python tool rebuilt it through
`bake_all_oracles` and graded it; `wc_dispatch` reports SKIP. On a fully built tree the two agree,
as above.

`wc_nondet` runs each baked area's exe against its own fixture three times and reports the areas
that answer differently. Same verdicts on the first 30 areas:

```
checked 30 area(s): 30 stable, 0 tolerated (all variants grade clean), 0 UNSTABLE (a variant grades red)
```

It needed one thing the Python tool got for free: `subprocess.run(input=...)` feeds stdin on a
thread. Writing stdin first deadlocks the moment a fixture is bigger than the 64 KB pipe buffer
(`account_usage_flow2`, 94 KB) — the parent blocks writing while the child blocks writing the
answer nobody is reading yet. The C runner writes on its own thread.

One deliberate improvement: a `--limit`/`--offset` run now writes
`.testbin/nondeterminism.partial.json` instead of overwriting the full-tree record, which the
Python tool did — that is how the 2,489-area artifact was destroyed mid-investigation.

`wc_printf_stubs` is byte-identical to the Python census in both modes (`--list` included,
148 lines): **81 hits in 63 files**. Two fidelity details had to be reproduced rather than
approximated — Python read the sources as UTF-8 *text*, so body lengths count characters (an
arrow is 1, not 3), and its `body.count("printf")` also counts `snprintf`/`fprintf`.

`wc_buffers` compares each `t_port_*.c` harness's `fgets` buffer with the longest line in its
own fixture. Identical output on this tree (2026-12-03):

```
harnesses with fgets+literal buffer: 2075
TRUNCATING now: 0
thin margins (< 2048 bytes): 1
  gateway_own_policy: headroom=485 (buffer=512, longest=27)
```

`wc_stub_shadow` reads the COFF symbol tables itself instead of spawning `nm.exe` once per
object. Same answer, measured on both on this tree (2026-12-03):

```
indexed 36027 defined symbols
0 area(s) link a stub for a symbol the tree defines
```

The Python version needed **~430 s** of `nm` subprocesses; the C tool does it in **3.7 s** and
returns the same two lines and the same exit code.

The arity audit was the first one replaced *to equal output*, as the rule demands:

```
harness arity: 3920 with extern | 174 zero-arg calls | 3414 match | 5 never called | 2311 no extern
```

That line is identical from the Python audit and from `wc_census --arity --prefix port__` on
this tree (2026-12-03). The 174 harnesses call a prototype that needs arguments with none and
can never compile; every one of them was a permanent red that read like a port divergence.

## Already C11

- `tools/wc_census.c` — **one** program for the fleet census:
  - gate state: `SENTINEL` / `WIRED` / `NO_HARNESS`
  - port parameters against the Python def's arity (`--quarry` supplies the `.py` sources)
  - stub bodies (`(void)x; return "literal";` and nothing else)
  - `--pop`: the module→file map (MIRRORED / HOMELESS / SPLIT / EMPTY_MIRROR / NO_POP)
  - `--arity [--prefix port__]`: harnesses whose call can never compile (zero args for a
    prototype that needs some)
  - build: `source build/winlibs-env.sh && gcc -std=c11 -O2 -o tests/watercup/build/wc_census.exe tools/wc_census.c`
- `tools/areas.c`, `tools/claims.c`, `tools/grade.c`, `tools/pop_targets.c`
- `tools/wc_stub_shadow.c` — parses COFF symbol tables out of every `.o` under `src/` and
  `lib/` and cross-checks the `.testbin/bake_all/_objcache` link records for stubs that
  shadow a defined symbol (the class that prints stack garbage and still reports zero
  mismatches). 36,027 symbols in 3.7 s, no subprocesses.
- `tests/watercup/wc_fast.c` — the runner (twins in bulk, harnesses, verdicts)
- `tests/watercup/wc_refixture.c` — finds inputs that make a gate's answer move
- `tests/watercup/wc_fast.c` also owns the classifiers: `PY TARGET GONE`,
  `GATE DEFECT`, `NON-DISCRIMINATING`, `PORT BLIND`, `TWIN BLIND`

## Measured (this tree, 2026-12-03)

`wc_census --repo . --quarry <quarry>` — 4,852 `.c` files, 22,623 gates:

```
sentinel        13796
wired            8826
no harness           1
  arity ok       2656
  arity drift    2103
  opaque params   123
  stub body         3
unknown symbol    193
```

The three stub bodies it names (`discord_make_handler`,
`file_tools_get_container_mirror_prefix_for_task`, `file_tools_registered_task_cwd_override`)
are templates no gate ever exercised. `create_with_progress_once` is a stub too, but its gate
is still a sentinel, so the wired-only count does not see it.

`--pop` with the same quarry — 5,497 modules: MIRRORED 1482, HOMELESS 28, SPLIT 878,
EMPTY_MIRROR 479, NO_POP 2630. The universe is wider than the last Python run: `tests/`,
hidden directories and any nested checkout are skipped (the quarry holds a full `slermes/`
clone that alone would add 51k modules), and `NO_POP` counts every `.py` the map never claims.

Speed, measured: 4,852 `.c` files and 66,799 Python defs indexed in **2.5 s**; the `--pop` map
in **0.8 s**.

## Port order (highest value first)

0. **Harness generation in C11** — the job `rewire_sentinels.py` did, driven off the census
   TSV: take a `SENTINEL` row whose `py_arity == params`, emit the harness, build, measure,
   restore on failure.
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

### `tools/wc_symbols.c` — and why the Python audit it resembles is NOT replaced

`wc_symbols` asks whether each object still defines the symbols `build/.dupes_symbols.json` records
for it. On this tree: **35,785 indexed symbols, 3 absent** — and all three are my own moves this
session (`event_from_row`, `room_from_row`, `user_event_id` left `hosted_rooms_gaps2.o` /
`hosted_rooms_gaps3.o` for `hosted_rooms_rows.c`). 80 indexed objects no longer exist.

`audit_object_symbols.py` asks a different question — it scans the SOURCE for definitions and checks
the object — and its verdicts carry a wrong label. Its worst line is:

```
STALE lib\libdb\sqlite3.c: 1337 defined-but-absent, e.g. ['corruptPageError', 'disable_simulated_io_errors', ...]
```

`corruptPageError` sits under `#ifdef SQLITE_DEBUG` (sqlite3.c line ~70268); `enable_simulated_io_errors`
is `SQLITE_TEST`. A release build cannot contain them and no rebuild will add them. "STALE" sends you
to rebuild a 9 MB amalgamation to fix nothing — 1,337 of its 89 candidates are this.

So the Python audit stays until a C replacement does the source-side scan AND can say `#IFDEF`
instead of `STALE`. `wc_symbols` is the compiled-truth half, not a replacement: it answers "did the
object keep what the index says", which the source scan cannot answer at all.

### `tools/wc_reach.c` replaces `audit_input_reach.py`

The Python one cannot run on this tree: a fixture line that is `null` makes `json.loads` return
`None`, and `d.get("in")` raises. `wc_reach` skips those lines, counts them (**227**), and asks the
same question.

First census: **481 harnesses carry an `in` object, 2,067 do not, 0 are blind**, and **15** forward the
whole object (`json_t *in = json_obj_get(rec, "in")` then hand it to the port, so the port reads the
fields and the harness never needs to name them). That distinction cost two wrong readings of my own
tool: the raw test flagged 15 harnesses as blind, and "does the file contain `\"in\"`" then flagged
*all* of them as forwarding because every harness header comment describes the line format. Strip
comments before asking; a comment is not code.

So the `cron_delivery_preds` class — 19 rows whose `in` keys were read at the top level — is not
present today. That is a measurement, not an assumption.

### `tools/wc_links.c` replaces `audit_links_product.py`

The Python one dies on the first `null` fixture line (`rec.get(key)` on None) and prints nothing at
all, so it has never answered its question here. `wc_links` answers it in **2.5 s** over all 2,548
areas: **2,300 areas name at least one function the product ships, 87 name functions absent from
slermes.exe, 161 name no function at all**.

The 87 are the worklist that matters -- gated ports that are not in the binary. Several look
convincing (`bedtier: bedrock_fast_mode_overrides`, `botnotice: automatic_notices_allowed`,
`auth_flow2: resolve_nous_access_token`), and the caveat is stated in the source: a static function
the compiler inlined has no name in the binary even though its code is there, so a hit proves
shipping and a miss is a question.

Matching is by SUFFIX (up to 24 characters per identifier) because the port prefixes its python
names -- `_normalize_git_bash_path` ships as `wo_normalize_git_bash_path`. Bare-name matching had
reported 769 areas absent that had shipped all along.

#### `wc_links --why`: the 87 absences are two different problems

| verdict | count |
| --- | --- |
| `C port exists, nothing calls it` | **9** |
| `no C body found` | **78** |

`bedtier` is the clearest of the nine: `bedtier_bedrock_fast_mode_overrides` is a complete port
(`src/agent/bedrock_service_tiers.c`) that no call site reaches, so the linker drops it and the
product never ships it. The other eight are the same shape.

The 78 are not "unported" in the usual sense -- those functions are called through flow seams
(`ri3_call(c, "automatic_notices_allowed", ...)` hands the call to a scripted io map by name), so the
logic may be inline in the flow port while no symbol of that name exists. That is a composition
question, not a stubbing question, and the two must not be conflated in a progress number.

### The fleet census (34 scripts, 240 s cap) and what TIMEOUT means

Measured with `wc_audits`: **23 OK, 3 CRASH, 5 TIMEOUT, 3 other**, `tree: 0 tracked path(s) changed`.

The 3 CRASHes are one bug: a `null` fixture line, `json.loads` returns `None`, `rec.get(...)` raises.
(`audit_input_reach.py` is replaced by `wc_reach`; `audit_input_dependence.py` and
`audit_links_product.py` — the latter now `wc_links` — are the others.)

**TIMEOUT is a budget, not a death certificate.** Measured directly:

| script | evidence |
| --- | --- |
| `audit_oracle_fields.py` | `--limit 40` = 12.5 s, `--limit 200 --jobs 6` = 76 s, 197/197 areas clean. 0.38 s/area ⇒ the full 2,548-area walk is ~16 min, so a 240 s cap *cannot* see it |
| `audit_oracle_coverage.py`, `audit_oracle_discrimination.py`, `poison_sweep.py` | same shape: 439 / 400+ line walkers with `--jobs` defaults of 6/8/4 and `--limit 0` |
| `audit_goto_skips.py` | different cause: no CLI at all, and it runs `cc -fsyntax-only -Wjump-misses-init` **once per .c file** across ~4,850 files |

So "5 dead instruments" was my inference from a 240 s cap, not a measurement. The next step for
`audit_goto_skips` is batching compiler invocations (20 files per call), not deleting the audit.

### A port compiled only by its gate does not ship

`extra_src` in a gate.json compiles the source straight into the harness, so a green gate says
nothing about whether the object is in the product link. Two ports written this way --
`src/gateway/hosted_rooms_actor.c` and `src/hermes_cli/active_sessions_holders.c` -- produced MATCH
verdicts while their `.o` files did not exist at all; the object gate found them as "source(s) have no
object" only because `make slermes` ran after them.

Rule: after adding a source, add its object to the right `CUPBOARD_*` in `build/objects.mk` in the
same commit, then confirm `.o` exists and `wc_links` no longer lists the area. `wc_links --why`
already names this state ("C port exists, nothing calls it" / absent from the binary), which is why it
is worth running after every port rather than trusting the gate alone.
