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

# Parity findings from ungated files

The gates cover 531 of 2,227 port files (`coverage-of-the-port.md`). Reading an ungated file for the price of a gate
occasionally turns up behaviour the gates were never able to see. This is where those go.

## F1. `commands_resolve` accepts abbreviations; Python does not

**C** -- `src/hermes_cli/commands.c:508`

    exact match (name or alias, case-insensitive)
    + input is "<cmd> <args>" and <cmd> matches  -> partial candidate
    + input is a PREFIX of the command name      -> partial candidate
    return the partial only if exactly one matched

**Python** -- `hermes_cli/commands.py:403`

    def resolve_command(name: str) -> CommandDef | None:
        return _COMMAND_LOOKUP.get(name.lower().lstrip("/"))

Exact dictionary lookup, nothing else. The two TUI call sites split the arguments off BEFORE resolving, which is how the
`<cmd> <args>` case is handled there:

    hermes_cli/cli_info_mixin.py:500          resolve_command(text.split(None, 1)[0].lower().lstrip('/'))
    hermes_cli/cli_model_switch_mixin.py:1118 resolve_command(text.split(None, 1)[0].lower().lstrip('/'))

**Consequence.** `/sessions --active` behaves the same on both sides. `/sess` does not: C resolves it to `/sessions`
because it is a unique prefix and exactly one command matches; Python finds nothing in the lookup and reports an unknown
command.

**Verdict: REAL_GAP, not a port defect.** The C is more permissive than the reference. Nothing in the Python tree
prefix-resolves a command name for dispatch -- `_prefix_completions` in `commands_completion.py` does it for TAB
completion only, and it offers candidates rather than choosing one.

**The decision this needs:** either the abbreviation is intended (then Python should gain it, and the C is ahead) or it is
not (then the C's two partial branches should go). It cannot stay split, because it is a user-visible difference in what
the same keystrokes do.

## Why the gates could not see it

`src/hermes_cli/commands.c` has no `t_port_commands.c`. 281 of its 319 PoP functions are called from outside the file, so
it is live product code, and its resolution logic is the kind a gate is good at: a string in, a struct out, no filesystem,
no clock, no network. It was simply never gated.

## F2. `TurnRetryState`: the C model is 23 bools of a 26-field dataclass

**Python** -- `agent/turn_retry_state.py`, 26 dataclass fields: 23 `bool` plus three `int`:

    invalid_encrypted_content_retry_visit: int | None
    reasoning_mandatory_retry_visit:       int | None
    auto_recovery_cycles_used:             int

**C** -- `src/agent/turn_retry_state.c` had 21 bools, and they were not the same 21.

Drift, both directions, confirmed by `grep` over the whole Python tree:

| | |
|---|---|
| Python fields with no C flag | `welcome_model_switch_attempted`, `welcome_route_heal_attempted`, `provider_auth_refresh_attempted`, `provider_stale_refresh_attempted`, `affordable_402_clamp_attempted` |
| C flags Python no longer has | `copilot_auth_retry_attempted`, `copilot_stale_cred_retry_attempted`, `invalid_encrypted_content_retry_attempted` (0 hits anywhere in the Python tree) |
| Python fields with no C representation at all | the three `int` fields above |

The missing guards are live, not cosmetic: `agent/turn_recovery.py:576` gates the whole welcome-model switch on
`welcome_model_switch_attempted` and `:610` gates the 402 clamp on `affordable_402_clamp_attempted`. A port without those
flags cannot fire either recovery branch.

**Fixed this session** -- the five live flags added (enum, name table, get/set, header), the three dead ones removed (no
callers: referenced only by `turn_retry_state.{c,h}`), and `native_compaction_reject_retry_attempted` declared in the
header, which it never had been. `gcc -std=c11 -O2 -Wall -Wextra -Werror` clean, product rebuilds, 24-case gate green.

**The three `int` fields are now modelled too.** Python's `int | None` maps to a C `int` with `TRS_NO_VISIT (-1)` as the
None sentinel, chosen because a visit number is the API-call counter and is never negative, so -1 cannot collide with a
real visit. `auto_recovery_cycles_used` is a plain int starting at 0. The gate covers them with seven int cases,
including the one that matters -- set 0 and unset must not be confused, since 0 is a real visit number.

Proved discriminating by mutation: initialising `reasoning_mandatory_retry_visit` to `0` instead of `TRS_NO_VISIT` fails
**6 of 31 cases**. Without that check the gate would have looked green over exactly the bug it exists to catch.

## Why the gates could not see either one

`src/agent/turn_retry_state.c` had no harness. Its API is 23 near-identical accessors -- exactly the shape where a
copy-paste index bug hides, and exactly the shape a compiler cannot check. `tests/t_port_turn_retry_state.c` now calls
every setter through a function-pointer table and snapshots all 23 flags after each one, so a setter or getter wired to the
wrong `IDX_` slot fails immediately. `src/hermes_cli/commands.c` still has no harness (F1) -- it is a hub with 96 handler
symbols and a large extern surface, so it needs an object-linked area rather than a single TU.

## F3. Six "flow" ports have zero callers outside their own file

Measured over `src/` and `lib/`: for each file, count how many of its PoP-marked symbols appear in any other file.

| file | PoP functions | with a caller outside the file |
| --- | --- | --- |
| `src/cli/gateway_inbound_flow2.c` | 21 | 0 |
| `src/cli/route_identity_flow.c` | 10 | 0 |
| `src/gateway/gateway_inbound_flow.c` | 20 | 0 |
| `src/gateway/run_inbound_flow3.c` | 18 | 0 |
| `src/gateway/session_authority_flow.c` | 29 | 0 |
| `src/gateway/session_authority_flow2.c` | 19 | 0 |
| `src/gateway/run.c` (for contrast) | 167 | 41 |

**Verdict: not a defect, but not product either.** These six are gate-only: harnesses exercise them and compare against
Python, and the binary's own inbound path is a different file. That is a legitimate porting stage -- write the port, prove it
against the reference, wire it later -- and it is dishonest only if it is counted as product behaviour. Reading the sweep's
"2,504 areas verified" as "the gateway works" would be exactly that mistake, and three of those six files are competing
inbound implementations of the same Python module, which means at most one can be the eventual wiring target.

Nothing to fix without knowing which inbound path is meant to ship. Recorded so the question is asked before the flow ports
are counted.

## F4. A third of the PoP markers point at nothing

`tests/watercup/audit_pop_targets.py` parses every `/* PoP: <c> @ <py file>:<py symbol> */` marker in `src/` and `lib/` and
checks the claim against the live Python tree (ast, no imports):

| | |
| --- | --- |
| markers | 27,011 |
| resolve to a live symbol | 22,647 (84%) |
| target `.py` does not exist | 1,131 |
| target file exists, symbol does not | 3,105 |
| non-Python targets (`electron/main.cjs` etc.) | excluded, not counted as defects |

**Validated, not assumed:** `validate_pop_targets.py` re-checks a random 8-row sample with anchored patterns
(`^def X(`, `^class X(`, `^X =`) and confirmed **8 of 8**. The first hand check got this wrong in the audit's favour --
`grep '^class SkillsHub'` matched `SkillsHubFetchBlocked` and made a missing symbol look present -- which is why the check
is anchored rather than substring.

**Verdict: annotation drift, not a product defect.** The C still has the functions; the Python they mirrored has moved on.
But it means the marker count is not a parity count, and any report that uses it as one is inflated by roughly a sixth of
the tree.

Worth fixing in the cheap direction: re-point or strike the 4,236 markers so the ratio means something again. That is a
mechanical pass once someone decides whether a stale marker should be retargeted or removed.

## F5. CreditsView lost a field and a branch upstream; our port has neither

Found by re-baking fixtures against current upstream and diffing one oracle mismatch.

**Python** (`agent/account_usage_nous.py`):

    @dataclass
    class CreditsView:
        logged_in: bool
        balance_lines: tuple[str, ...] = ()
        identity_line: Optional[str] = None
        topup_url: Optional[str] = None
        depleted: bool = False
        failure: Optional[BillingLookupFailure] = None      # <-- new

    except Exception as exc:
        from hermes_cli.nous_billing import classify_billing_lookup_failure
        return CreditsView(logged_in=False, failure=classify_billing_lookup_failure(exc))
    ...
    if account.source == "error":
        return CreditsView(logged_in=False, failure=account.failure)

**C** (`src/agent/account_usage_nous_flow2.c`): `aun2_cv_carrier` builds
`{logged_in, balance_lines, identity_line, topup_url, depleted}` -- no `failure`; the fail-open path returns
`not_logged_in` unchanged instead of carrying a classified failure; and there is no `account.source == "error"` branch at
all.

**Consequence:** a failed billing lookup returns a bare "not logged in" view with no reason on the C side, where upstream
distinguishes credential-refused from outage. The user-visible difference is the difference between "you are logged out" and
"your credential was refused".

**Not a text fix.** It needs: a `failure` slot on the carrier, a `classify_billing_lookup_failure` seam, the
`source == "error"` branch, and fixtures that script the classification. Recorded rather than half-ported.

## Fixture staleness found in the same pass

`account_usage_nous_flow2`'s `fetch_portal_account` objects carried no `source`, while upstream reads `account.source`
directly (no `getattr` default), so live Python raised `AttributeError: 'types.SimpleNamespace' object has no attribute
'source'`. Real portal accounts always carry it. 15 fixture rows updated; mismatches in that area 27 -> 22 (the remaining
22 are the F5 gap).

## F6. `_` and `-` are one command upstream since 2026-11-28; our resolver rejected the underscore form

Found by grading `commands_flow3` after the pull. The 38 mismatches there were the oracle raising
`NameError: name 'normalize_command_name' is not defined` -- but chasing that symbol turn up a real port defect.

**Upstream** (`hermes_cli/commands.py:413`, added in `998f1ef7f9` **2026-11-28**):

    def normalize_command_name(name: str) -> str:
        """Lookup key for a typed command name: no slash, lowercase, ``_`` spelled ``-``.
        Telegram cannot send ``-``, so ``/set_home`` and ``/set-home`` are one command."""
        return name.strip().lstrip("/").lower().replace("_", "-")

`resolve_command` now looks up `_COMMAND_LOOKUP.get(normalize_command_name(name))`.

**C** (`src/hermes_cli/commands.c:508`) compared with `strcasecmp` and nothing else. Our registry spells
`/session-search`, `/tools-verify`, `/reload-mcp`, so a Telegram user typing **`/session_search`** -- the only form Telegram
can send -- resolved to nothing. Upstream had accepted it for two days.

**Fixed:** `cmd_norm_key()` lowercases and folds `_` to `-` before every comparison, so exact, `<cmd> <args>` and the
unique-prefix path all see the same key. Product rebuilds clean.

**Not gated.** `commands.c` still has no harness (F1: 96 handler symbols, needs an object-linked area), so this fix is
verified by reading upstream's source and by the object building -- not by a case. That is stated rather than implied.

## Why the pull found this and the sweep did not

The port was written before 2026-11-28. The fixtures were baked before it too, and the sweep compares the C against those
fixtures. Two days of upstream work sat invisible behind a frozen reference -- the same mechanism as
`upstream-drift-blindspot.md`, here with a user-visible consequence: a command a Telegram user cannot spell failing to
resolve.

## F7. `CommandDef` gained `folded_hints`; the C struct has no such field

Surfaced only after the oracle's own drift was removed (see below) -- `commands_flow3` went 38 -> 25 mismatches, and what
was left is a real difference:

    C  {"name":"new", ..., "args_hint":"[name]", "subcommands":[], ...}
    PY {"name":"new", ..., "args_hint":"[name]", "folded_hints":[], "subcommands":[], ...}

Upstream `hermes_cli/commands.py`:

    # ``args_hint`` alternatives owned by a folded slash-access key (FOLDED_PERMISSION_FORMS):
    # ((key, alternative), ...). Restricted help drops an alternative its caller's grants lack.
    folded_hints: tuple[tuple[str, str], ...] = ()

So this is not cosmetic: restricted help uses the field to drop an argument alternative the caller's grants lack. A port
without it will always show the full alternative set.

**Open.** Needs the struct field, the values from `FOLDED_PERMISSION_FORMS`, and the serialized form. Not attempted in this
pass because the table values have to be ported with it or the field is a lie.

## Oracle stub drift, found on the way (fixed)

Two areas were red because their oracle stubs were older than upstream, not because the port was wrong:

| area | cause | fix | result |
| --- | --- | --- | --- |
| `vision_analysis_flow` | upstream moved `tools/url_safety.py` -> `utils/url_safety.py`; oracle stubbed only the old path | stub both paths, plus `tools.context` (lazily imported on several paths) | 39 -> **0** mismatches, 178 cases |
| `commands_flow3` | upstream's `resolve_command` now calls `normalize_command_name`, which the oracle never extracted | add it to `HELPER_DEFS` | 38 -> 25, exposing F7 |

Both were being counted as port defects. The recipe is per-area and small, but it is not mechanical: a generic catch-all stub
would fabricate attributes without recording them on the trace, and the trace is compared -- the stub has to be as specific
as the seam.

## Oracle stub drift, second instance: upstream consolidated helpers into `tools/context.py`

`tool_executor_flow` was red because `agent/tool_executor.py:713` now does `from tools.context import hosted_tool_refusal`,
where the oracle stubbed `tools.hosted_tool_policy`. Stubbing the new path under the SAME scripted seam name
(`import_hosted_tool_policy`) keeps the recorded trace identical to what the C harness scripts, and took the area's
mismatches down. `bound_tool_progress` had moved there too.

The general shape, twice now:

    upstream MOVES a module  ->  the oracle's stub list is stale
                             ->  the reference raises ModuleNotFoundError
                             ->  the case is graded "python raised" and counted as a port defect

Nothing about the C changed in either case. The tell is a `PY: {"__raise__": "ModuleNotFoundError"/"ImportError"}` whose
message names a module the oracle never declared.

Not every module can be stubbed this way: `tools.mcp` is imported by name only in paths whose seam the harness does not
script, so stubbing it would fabricate a call the C never makes and the trace would diverge for the wrong reason. Those stay
red until the port models the import.

## F8. RETRACTED — I claimed a port gap that was an oracle gap

First version of this section said the port prunes tool output without archiving it, citing
`agent/context_compressor_prune.py:237`. **That was wrong**, and it is worth keeping as the worked example of the failure mode.

What happened: `context_budget_flow` graded `python raised: No module named 'tools.results'`. I read the upstream import,
saw `archive_pruned_originals`, looked at the mismatch's `ret GOT` (a stubbed row), and concluded the C never archives.

The C does archive:

    src/agent/context_budget_flow.c:1012   json_t *ar = cbg_call(io, "archive_pruned_originals", a2);
    src/agent/context_budget_flow.c:40     archive_compaction_drops / archive_pruned_originals -> [rows, written, kept]
    tests/fixtures/context_budget_flow.jsonl   "archive_pruned_originals" scripted 10 times

The file header of the port documents the behaviour and the fixture scripts it ten times. One grep would have shown it.
`ret GOT` was the **answer** for that case, not evidence about the code path -- the case's input simply does not prune a row
that needs archiving.

Correct cause: the oracle stubbed `tools.tool_result_storage` and upstream moved those helpers to `tools/results`. Stubbing
the new path took the area 25 -> 19. Two sub-lessons inside it:

- `_archive_backend` is a silent bind upstream, not a recorded call: a recording stub raises `no script for
  _archive_backend`, and setting it to `None` raises `'NoneType' object is not callable`. It is a function that must be
  callable and silent.
- The remaining 19 are a trace divergence on `_backend_reads_host_files` branching -- real, and not yet diagnosed.

**Rule this cost me:** before asserting the port lacks a behaviour, grep `src/` for the behaviour's seam name. An answer
payload shows one case; the source shows every case.

## F9. `mkdir_under_hermes_home`: the port inlines a helper, the oracle treats it as foreign

Found by removing a NameError, not by reading code. `photon_auth_flow2`'s `_save_auth` cases all died with
`name 'mkdir_under_hermes_home' is not defined`; binding it took the cause to a trace divergence with the count unchanged:

    trace[1] want (PY) = {"name": "os.getpid", "args": {}, "ret": 123}
    trace[1] got  (C)  = {"name": "path.mkdir", "args": {"path": "/h", "parents": true, "exist_ok": true}, "ret": null}

Upstream's helper is `hermes_constants.mkdir_under_hermes_home` (hermes_constants.py:495), whose body is a
`Path.mkdir(parents=True, exist_ok=True)`. Our port inlines it and records the `path.mkdir` call; the oracle's stub records
nothing, so the two traces start at different events.

The port is arguably right about behaviour and the oracle is modelling the helper as opaque. Aligning them needs a decision,
not a patch: either

- the oracle binds a helper that emits the same `path.mkdir` event the C does (faithful to the helper's body), or
- the C records one `mkdir_under_hermes_home` event and leaves the expansion to that module.

Both are defensible; they are not interchangeable, because the first makes the helper's internals part of the contract while
the second keeps it a black box. Until it is chosen, the area stays red at 25 with a known cause.

## F10. Upstream added a "profile runs elsewhere" refusal; nothing here models it

`main_cli_flow3`, 25 cases. The oracle's PY trace stops at event 90 with a bare `ImportError`; the C continues to 96.
Naming the divergence index (rather than dumping the first 800 characters of both payloads) is what made it legible.

`hermes_cli/main_container.py` (a module that did not exist when this area was ported):

    from hermes_cli.config import get_container_exec_info
    from hermes_cli.profiles_run_elsewhere import run_elsewhere_refusal
    from hermes_constants import get_hermes_home

`run_elsewhere_refusal` appears **zero** times in `src/`, in `tests/fixtures/main_cli_flow3.jsonl`, and in the oracle. It is a
refusal path: a profile whose work is running elsewhere is refused locally. The port has no concept of it, so it would start
the agent in a case where upstream declines.

**Open, and not stubbed green.** Adding a silent stub for the module would let PY proceed, the answers would agree, and the
area would go green -- while nothing tests the refusal, because no fixture exercises it. The gap is not "the oracle cannot
import a module"; it is "upstream refuses where we start, and no fixture asks either side". Clearing it needs fixture cases
for the refusal before any port work.

## F11. `_expand_git_reference` skips the git-usability gate

Found through `context_references_flow3` (15 -> 8 after the `tools.context` stub fix). Upstream:

    agent/context_references.py:477
    def _expand_git_reference(ref, cwd, args, label):
        if not inspect_git(cwd=cwd).usable:
            return f"{ref.raw}: git is not available", None
        env = noninteractive_repo_git_env(cwd)          # GHSA-7x36-8jrh-v4pw: repo config must not execute code
        if env is None:
            return f"{ref.raw}: {FILTER_DISCOVERY_FAILED}", None

In the port:

- `_expand_git_reference` exists (`src/agent/context_references.c`, `src/agent/context_references_flow.c`)
- `noninteractive_repo_git_env` and `FILTER_DISCOVERY_FAILED` exist (`src/cli/port_web_git_flow.c`) -- the security guard IS ported
- `inspect_git` appears **nowhere** in `src/`, and neither does the string "git is not available"

So the port expands a `git:` reference on a host where git is unusable, instead of returning the refusal. The gate in front of the
security guard is missing while the guard itself is present -- i.e. the risky path is reachable without the pre-check.

**FIXED in the flow port, verified.** `src/agent/context_references_flow3.c:cr3_expand_git_reference` now calls the
`inspect_git` seam before `noninteractive_env` and returns `"<raw>: git is not available"` when `.usable` is false.

Implementation across all three layers, because a new seam needs all three:

1. **C**: the gate, reading `usable` from the seam's return.
2. **Oracle**: `inspect_git` is a plain module-level import in the target, so it is bound in the namespace and wrapped so
   the scripted dict is reachable as `.usable`.
3. **Fixture**: the eight existing `expand_git_reference` cases got `"inspect_git": {"usable": true}`, and **one new case**
   carries `{"usable": false}`. That case's expected answer is `["@diff: git is not available", null]` with the trace
   `[{"ev": "inspect_git", "args": {"cwd": "/w"}, "ret": {"usable": false}}]` -- the branch had never been exercised by any
   fixture, so nothing before this could have caught the omission.

`context_references_flow3`: 8 mismatches -> **0 of 88 cases**; bake green, record green, sweep MATCH.

**Still open, and I have not verified it:** the *product* has its own port of the same function,
`src/agent/context_references.c:expand_git_ref`, which I did **not** change. It has no usability pre-check, and I did not
confirm what it does when `git` is absent -- it may refuse through its own command-failure path with a different message,
or it may not. That needs a test before it can be called fixed; claiming either way from reading the top of the function
would be exactly the F8 mistake again.

## F12. `_forward_relay_fronted_run` forwarded paused jobs (port defect, fixed)

The only finding in this hunt where the C was wrong. Upstream:

    tools/cronjob_tools.py:132
    if not _relay_fronted_delivery_platforms(job): return None
    if not is_job_runnable(job):                   # the gateway's trigger_job would resume it;
        return _dumps({"success": False,               a local run can't deliver
                       "error": NOT_RUNNABLE_ERROR})

The port went straight from the relay-platform check to `get_secret`, so a paused/disabled job was **dispatched to the
gateway** instead of refused. `is_job_runnable` is pure (`cron/jobs.py:540`: `bool(job.get("enabled", True)) and not
_has_pause_marker(job)`, marker = `state.strip() == "paused"` or truthy `paused_at`), so it is computed inline rather than
seamed -- no fixture scripts it on this path because upstream never calls out of process.

Two oracle defects had to be cleared before the port defect was even visible:

- the namespace default was `NS_CT["is_job_runnable"] = lambda *a, **k: None` -- falsy, so the reference refused EVERY job
  and looked correct only by accident;
- `_try_dispatch_background_run` imports `from agent.subagents.background import ...`, a module the oracle didn't stub, so
  the reference silently took its `except` branch and refused to dispatch.

`rest_revive2` after all three: **18 -> 0**, bake green, record green, sweep MATCH (193 cases).

The ordering lesson: a red area had a real bug hiding behind two instrument bugs. Fixing only the instrument would have
shown "green"; fixing only the port would have left the area red and looked like the port was still wrong.

## F13 / F14. Branches upstream added that neither the port nor any fixture has

Both surfaced as import errors and neither is a stub problem, so both stay red.

**F13 — `_unloaded` homes in scheduler delivery.** `cron/scheduler_delivery.py` (and `scheduler_preflight.py:539`) ends with
`from cron import scheduler_delivery_unloaded as _unloaded`, then uses `_unloaded.moved_platform_hint(...)`,
`_unloaded._unloaded_home_platforms()` and `_unloaded._unloaded_home_error(...)` to refuse delivery to a platform whose home
was moved. Evidence of the gap: `src/` has **no** occurrence of any of the three names, and
`tests/fixtures/scheduler_delivery_flow2.jsonl` scripts none of them. A stub returning falsy would make the area green
while the refusal path stays unimplemented — the same fake-green trap as F8.

**F14 — approval authority listing.** `matrix_adapter_flow3`'s `_handle_approval_reaction` imports
`list_gateway_approval_authority` from `tools.approval`. The oracle stubs `tools.approval` (only
`resolve_gateway_approval_card`), `src/` has no such symbol, and the fixture scripts it zero times.

Both need fixtures before code: without a case that reaches the branch, implementing it cannot be verified and stubbing
it cannot be distinguished from deleting it.

## F7 CLOSED, and F15 fell out of it: the help lines dropped an alias

`commands_flow3` 25 -> **0 of 91 cases**, sweep MATCH. Three layers, again:

1. **Fixture modelled a stale `CommandDef`**: 326 command dicts carried 15 fields and no `folded_hints`, so the port could
   never be shown to pass the field through. All 326 got `"folded_hints": []` (the dataclass default) plus **one new case
   carrying a non-empty pair list**, so the passthrough is exercised rather than assumed.
2. **Oracle extraction list was incomplete**: upstream added `_hint_for`, `retired_command` and the constants
   `FOLDED_PERMISSION_FORMS` / `RETIRED_COMMANDS`. Functions go in `HELPER_DEFS`, constants in `CONSTS` -- putting a
   constant in the wrong one fails as `FATAL def not found`.
3. **F15, a real port defect**: `hermes_cli/commands.py:632` builds `alias_parts = [f"`/{a}`" for a in cmd.aliases]` with
   **no filtering**, while the port suppressed an alias whose dash->underscore form equalled the command name. So
   `/reload_mcp` rendered without its `reload-mcp` note:

       C  "`/reload_mcp` -- Reload"
       PY "`/reload_mcp` -- Reload (aliases: `reload-mcp`)"

   The filter is removed; the alias note matches.

**How F15 was found is the point.** It was invisible until (a) the fixture's `t` stub existed so the alias-note call could
complete, and (b) the stub value was corrected -- `t` is called with *different keys* on this path (`slash.shared.alias_note`,
not the usage suffix), so a single wrong value produced a mismatch that looked like a port bug and was not. Two wrong
diagnoses happened before the real one; each was a claim about the port read off an instrument I had just changed myself.

## F16. The halted-import error named the old module

`platforms_base_flow3`'s last case compared two errors that differed only in a module name:

    C  ModuleNotFoundError: import of tools.hosted_tool_policy halted; None in sys.modules
    PY ModuleNotFoundError: import of tools.context halted; None in sys.modules

Upstream imports `host_feature_enabled` from `tools.context` (`gateway/platforms/base.py:1036`); the port still named the
module it used to live in. Same class as every other move in this hunt, but the *error text* was the only observable,
so the fix is a string, not a branch -- `src/gateway/platforms/platforms_base_flow3.c` now names `tools.context`.

`platforms_base_flow3`: 1 -> **0 of 87**, sweep MATCH.

Worth noting for future area work: when a move like this happens, **every** hardcoded reference to the old module name is a
candidate defect, including exception messages and doc comments. The comment above the line still said
`tools.hosted_tool_policy` and had to be corrected with it.

## browser_tools_flow closed (29 -> 0)

The last case needed two more of the same moves: `browser.session_cloud` (`browser_section`, :211) and
`browser.session_real_profile` (`real_profile_fallback_note`, :196). The oracle stubbed only the `tools.`-prefixed originals,
so the reference raised `ModuleNotFoundError` where the port kept running.

## F17 (fixed) and F18 (open): the archive gate was the wrong predicate, and the filter is missing

`context_budget_flow` 25 -> **8**. Two distinct things, one fixed, one named.

**F17, fixed.** Upstream `agent/context_compressor_window.py:178` gates the whole demote path on

    if _archive_backend() is None:
        return plan, 0, [], 0

The port gated on `_backend_reads_host_files()` instead -- a function that upstream calls only *inside*
`tools/results.py:620`, never on this path. So the port recorded a seam upstream never calls and skipped the one it does.

The oracle had made this unfalsifiable: its `tools.results` stub set `_archive_backend = lambda *a, **k: None`, and since
upstream's test is `is None`, the reference early-returned on **every** case. Everything behind that gate -- the whole demote
path -- had never been exercised by any fixture. Making it a recording seam, adding `"_archive_backend": {...}` to the 12
affected cases and one new case with `null` took 19 -> 8.

A silent stub of a *gate* is worse than a silent stub of a leaf: it doesn't just fail to record, it makes the branch
unreachable and the area look healthy.

**F18, open.** `_assemble_with_archive_list` (`agent/context_compressor_window.py:145`) imports `_DB_PERSISTED_MARKER` and
builds its `rows` argument with a filtered generator:

    from agent.context_compressor import _DB_PERSISTED_MARKER
    named = pruned_archive_refs(row for idx, msg in enumerate(messages)
        if (row := msg if idx not in scan.summary_indices or not (msg.get(_DB_PERSISTED_MARKER) or isinstance(...))))

The port calls `import_const` for neither, and passes `"rows": messages` wholesale. So a summary row that is already stored
contributes its archive refs again, where upstream counts only its unwrapped prior-tail content -- the case the docstring
calls "lists never re-stack". That is a behavioural difference on the retention/pointer path, not a stub gap, and the
remaining 8 cases are the ones that reach it.

## F19: the parked-profile gate was skipped, and two signatures were stale

`hermes_cli/gateway_migrate.py:617`:

    if not platform_binds_port(platform.value, platform_config.extra,
                               home=profile.home,
                               discover=not profile_is_parked(profile.home)):

`profile_is_parked(profile.home)` is evaluated **as an argument**, so it runs *before* the bind check, and its result is
negated into `discover`. The port called `platform_binds_port(platform, extra)` with neither `home=` nor `discover=`, and
never called `profile_is_parked` at all -- so a parked profile still had its ports discovered. Fixed in
`src/cli/gateway_migrate_flow2.c`; the fixture gained `"profile_is_parked": false` on the 6 existing cases and one new case
with `true`, so the parked branch is exercised rather than assumed.

Two oracle stubs were also behind the reference signature: `platform_binds_port(pv, extra=None)` and
`platform_serves_profile_prefix(pv)` did not accept the new `home`/`discover` keywords, so the reference raised `TypeError`
where the port returned a value. Both now match `gateway_migrate.py:539,617`.

### grade and sweep are not the same instrument, and I misread them once

After the fix `sweep --area gateway_migrate_flow2` reports **MATCH** while `grade --only gateway_migrate_flow2` reports
`5 RAISE RuntimeError`. For a while I recorded that as an unresolved contradiction. It is not one, and the answer was in
`tools/grade.c`'s own header, which I had not re-read:

    For every area badged RED, run the harness, feed its stdout to the oracle, and record WHY the red is red.
      RAISE:<ExcName>  the oracle itself crashed (its own defect, not the port's)
      DIFF             a genuine answer difference

`sweep` compares the **binary's stdout to `.expected`** -- that is the parity gate. `grade` **replays the harness's answers
through the oracle** and prints the oracle's own "N mismatches" line; its `RAISE` category is explicitly defined as the
oracle crashing, not the port. So `5 RAISE` here says the reference driver crashed on replay of those five cases (a stub
sentinel, `RuntimeError("x")`), while the recorded expectation and the port still agree byte for byte.

The rule: **sweep decides parity; grade only explains a red.** Running grade on a green area produces a number that looks
alarming and measures the reference harness, not the port. I nearly recorded a healthy area as blocked on the strength of it.

## F20: a stub bound before it was replaced

`tui_methods_flow` 13 -> **0 of 174**, bake green, record green, sweep MATCH.

The oracle aliased the new package path to the old stub module:

    MCPCOMMON_MOD = stub_mod("tools.mcp_tool_common")
    ...
    MCP_COMMON_MOD.mcp_server_enabled = MCPCOMMON_MOD.mcp_server_enabled if hasattr(...) else (lambda *a, **k: False)
    ...
    MCPCOMMON_MOD.mcp_server_enabled = rec(ctx, "mcp_server_enabled", lambda entry: {"entry": entry})   # LATER

Line order made it wrong: the alias copied the **silent** `lambda *a, **k: False` because the recording version did not
exist yet. So the reference answered `False` without recording, while the port recorded the call and answered from the
script -- the fixture then demanded a trace the port was right to produce.

The general defect class: **an alias is a binding, not a reference.** If the target is rebound later in the same setup, the
alias is a snapshot of the old value. Rebinding it after the replacements is the fix; keeping the aliases adjacent to the
definitions they mirror is the way to avoid it.

## F21: the recovery hint named commands that no longer exist

`backup_flow2` 14 -> 6 -> **0 of 96**, sweep MATCH. All six were one string:

    C  "... run `/snapshot list`, then `/snapshot restore <id>` (CLI only)."
    PY "... run `/backup snapshot list`, then `/backup snapshot restore <id>` (CLI only)."

`hermes_cli/backup.py:73` moved the subcommands under `/backup`; the port kept the pre-move spelling. This is the worst
kind of text drift: the hint is *advice to a user*, and following the port's version would have run commands the CLI no
longer accepts. Fixed in `src/cli/backup_flow2.c`.

## F22: the pending-round walk-back only understood /steer

`context_compressor_flow4` 1 -> **0 of 82**, sweep MATCH.

`agent/context_compressor.py:1285`:

    while end and messages[end - 1].get("role") not in ("assistant", "tool"):
        end -= 1

It walks back over **every** row that is not the model's answer -- a `/steer`, a background-process notice delivered as a
user row, a prompt queued behind the turn. The port walked back only over rows whose `display_kind` was the steer marker:

    C   [3, 3]   (empty round: the trailing user row stopped the walk immediately)
    PY  [0, 2]   (the tool round is pending; two rows)

So after a background notice or a queued prompt, the port reported "no pending tool round" and the caller compressed a round
the model still had to answer. The fix replaces the marker test with the role test -- the docstring lists three kinds of
interleaved row and the port only knew one of them.

## F23: dead agent-CLI logins were pruned, and the CLI would fall back to its default login

`credential_pool_flow` 2 -> **0 of 7**, sweep MATCH.

`agent/credential_pool.py:2010`:

    if _is_manual_source(entry.source) and not auth_mod.pool_is_per_profile(self.provider):

The comment above it states the stake: *"Agent-CLI logins stay: an emptied pool reads as 'none configured' and the CLI
would quietly run on its default login."* A DEAD manual entry is pruned after a 24h quiet window **unless** the provider's
pool is per-profile (`external_process`, i.e. the claude-code / codex CLI logins). The port had no `pool_is_per_profile`
anywhere in `src/` -- it pruned every manual DEAD entry.

Consequence: after a day an expired CLI login was deleted from the pool, the pool read as empty, and the CLI silently ran on
whatever default login the machine had -- a credential *substitution*, not just a missing feature.

Fixed in `src/agent/port_credential_pool_flow.c` (seam call in the DEAD branch). The reference side needed the same symbol:
`hermes_cli/auth_plugin_providers.py:326` defines it and `hermes_cli/auth.py:259` re-imports it into the auth namespace, so
`auth_mod.pool_is_per_profile` resolves in production but was absent from the stub module. Fixture: 3 cases now script
`pool_is_per_profile`, one of them with `true`, and `state.provider` was added to all 7 `available_entries` cases -- they had
only `_entries`, so no case had ever reached the guard.

## F24: the read ceiling was stubbed at the old module path, so the reference read the machine's config

`fileopscommon` 2 -> **0 of 49**, sweep MATCH.

The port was right and the *oracle* was wrong:

    C   {"offset": 3, "limit": 50}      (case "huge limit clamped", max_lines=50)
    PY  {"offset": 3, "limit": 2000}

`tools/file_operations_common.py:322` does `from tools.results import get_max_lines`. The oracle stubbed
`tools.tool_output_limits.get_max_lines` -- the module the symbol *used* to live in -- so the reference silently read the
host's real `config.yaml` ceiling while the port was handed the case's `max_lines`. Two of 49 cases disagreed purely
because of where the stub was installed.

Same shape as F17 (wrong gate predicate) and F16 (stale module name): **when a helper moves, every stub of its old path is a
measurement that no longer reaches the code.** The fixture's `max_lines` seam is now honoured on both sides.

## F25: `gateway install --if-missing` was replaced by a guess

`gw_service_lifecycle` 52 -> 42 -> 32 -> **0 of 170**, sweep MATCH.

`hermes_cli/gateway.py:5102`:

    from hermes_cli.gateway_setup_service import install_after_setup
    if getattr(args, "if_missing", False) and not install_after_setup(args):
        return

`install_after_setup` (`gateway_setup_service.py:129`) is setup's single consent question and has four outcomes: already
installed (print, don't install), a recorded **decline** (print, don't install), an unanswered question (ask once),
container / no-service-manager (print setup's guidance). It returns True only when the user spelled out an install.

The port replaced all four with one test of its own -- `if (if_missing && installed_service_kind() != NULL)` -- which is
only the *first* outcome. **A recorded decline, or a container host, went on to install a system service.** Fixed by modelling
the hand-off as a seam (`install_after_setup(ctx, args)` in `gwsl_seams_t`) and returning when it comes back false.

Three oracle defects were hiding behind the same area:

* the `hermes_constants` stub omitted `PROFILE_ID_RE` (`hermes_constants.py:415`), so every `profile_name_from_home` case
  died with `ImportError` before running;
* `hermes_cli.gateway_setup_service` did not export `install_after_setup` at all;
* the `gateway` package stub had no `__path__`, so `from gateway.systemd_scope import ...` (`gateway.py:4924`) raised
  `No module named 'gateway.systemd_scope'; 'gateway' is not a package`.

Fixture: the existing `if_missing` case now exercises the decline path, and a new case scripts `install_after_setup: true` so
the proceed branch is reached rather than assumed.

## F26: `SendResult` grew `link_fallback`; every adapter harness modelled the old 8-field struct

Seven adapter areas closed on one cause: **photon 26 -> 0, signal 7 -> 0, signal_flow2 10 -> 0, buzz 12 -> 0,
relay 6 -> 0, relay_flow2 23 -> 0, irc 15 -> 0** (111 cases), all sweep MATCH.

`gateway/platforms/base.py:1582` added to `SendResult`:

    link_fallback: bool = False  # a media URL went out as text in place of a refused upload: not delivered media

`link_fallback` appeared **zero times in `src/`**. The field is not decoration: `base.py:2880` reads
`delivered = delivered or not img_result.link_fallback`, so a URL-as-text fallback must not count as delivered media.
Without the field the port reports media delivery that never happened -- and at `base.py:2895` the flag is what
distinguishes a native adapter's own upload from `super()`'s text fallback.

Every adapter file builds its own projection of that dataclass, so thirteen builders needed the field added in the
dataclass's position (between `continuation_message_ids` and `error_kind`). One of them (`relay_adapter_flow2.c`) had **two**
builders; fixing only the first left 8 cases still red, and the second needed a bool coercion because the source key is
absent on the non-re-projected path (`ra2_sr_field` yields JSON null, not `false`).

## F27: the message-event projection compared a clock

`irc_adapter_flow` 15 -> 0 of 268. `MessageEvent` (`gateway/platforms/event.py:158,162,165`) carries three fields the port
did not project:

    _turn_origin: Optional[str] = field(default=None, ...)
    _received_at: float = field(default_factory=time.time, ..., compare=False)
    _mute_exempt: bool = field(default=False, ...)

`_turn_origin` and `_mute_exempt` are ordinary fields and were added to the port. `_received_at` is `compare=False`: upstream
equality **ignores** it, and it is a `time.time()` read, so a projection that includes it turns every message into a
clock-skew divergence no port can ever satisfy. It is now excluded on both sides, with the reason recorded in the oracle in
the same comment. The general rule: **a projection must mirror the dataclass's compare semantics, not `asdict()`'s output.**

## F28: a raw mkdir resurrected a deleted profile home

`google_chat_adapter_flow2` 6 -> **0 of 184**, sweep MATCH.

`gateway/lifecycle_ledger.py:218-232` and `plugins/platforms/google_chat/adapter.py:557-560` no longer create directories
with `path.parent.mkdir(parents=True, exist_ok=True)`:

    from hermes_constants import mkdir_under_hermes_home
    mkdir_under_hermes_home(path.parent)  # a dead profile home: skipped, not recreated

`mkdir_under_hermes_home` (`hermes_constants.py:495`) exists to *refuse*: "a named home is never created, even when a delete
or rename lands after the liveness check: a descendant then raises FileNotFoundError, and the home as path is left missing
for the caller's write to fail." The port still did a raw `mkdir -- so a delete that landed after the check was **silently
undone**: the ledger recreated the profile directory and then wrote into it.

Also fixed in the port: the import is hoisted above the `try` (adapter.py:557) so it fires before `_bot_id_cache_path`, and
one helper still looped `i < 8` over a `keys[]` array that now has nine entries -- a hardcoded bound over a growing table
drops the last field silently.

## F30 — a stub that carries only the seams known when it was written

**Measured before:** 38 areas graded SILENT with `ImportError: cannot import name '<sym>' from '<mod>'`
(`utils.publish_new_file` 5, `utils.atomic_json_write` 4, `hermes_cli.__release_date__` 2, then singletons).
**After:** 19 areas green (bake green, record green, sweep MATCH); 2 more now measure real mismatches.

Two distinct defects, one symptom.

1. **The stub is frozen in time.** Oracles build `m = types.ModuleType("utils")` and populate the seams they needed
   when they were authored. Upstream later added `from utils import publish_new_file` to the reference, so the stub is
   one attribute short and the area dies before any case runs. `quarry_paths.quarry_stub()` now copies the REAL module's
   attribute set first and applies the oracle's overrides second — seam behaviour preserved, every imported symbol
   resolvable. Dunders are copied too: `__release_date__` is a dunder, and skipping dunders is how the first attempt
   reproduced the same ImportError.

2. **`__path__ = []` is a trap.** Two oracles set it to signal "stub package, no real submodules". That is exactly the
   condition that breaks `from agent.credential_auth_recovery import end_auth_episodes` and
   `from hermes_cli.clarify import ClarifyLine`: the package is real, only some seams are stubbed, so `__path__` must
   point at the quarry directory. `w11_turnrespon_df1eeb` and `w12_cliinitmi_95d44d` went green on that one line.

Also fixed here: the batch driver read a CRLF task list with `$(cat …)`, so every area name carried a trailing `\r`,
matched nothing, and reported `baked=0 oracle_ok=0` — a silent no-op that looks like a clean run. `tr -d '\r'` is now
part of the loop.

**Left red on purpose:** `w20_search_de6deb` (5 real mismatches in `store_call`) and `w10_modelsdete_a35568`
(6 mismatches) now *measure* instead of grading SILENT; neither is patched to green.

## F31 — the caller contract moved; the oracle and the port were both still on the old one

Two different failures with one shape: a function whose *inputs* changed upstream.

**A. `KeyError` in the oracle (measurement was blind, not the port).**
`w21_methodstoo_16216e` reported 50/50 mismatches, every one `live-error=KeyError('tools.mcp.config')`.
The MCP helpers moved into a package (`tools/mcp/{config,scope,common,liveness}.py`), so the live module asks
`_tools_mod("tools.mcp.config")`; the oracle's `modules` map still held the flat `tools.mcp_tool_config` keys and
`build_state` raised on the lookup before any function ran. Registering the new dotted names (plus the five new
collaborators: `hermes_cli.agent_plugins`, `hermes_cli.plugins_manifest`, `hermes_cli.plugins_cmd_catalog`,
`hermes_platform.declaration`, `tools.mcp.liveness`) took the area **50 → 0**.
Same class in `w30_search_d40ff0_p2`: `_search_cjk` now builds `filters = {k: route[k] for k in (… "session_ids",
"compacted_in_session")}` — it *indexes* the route, so the oracle's partial dict raised `KeyError('session_ids')`.
The oracle now passes the full caller keyword set. **3 areas, 52 cases, all blind to real behaviour.**

**B. Real port divergences the fix exposed (these are the interesting ones).**
- `message_storage_state` returned `{session_id, visibility}`; upstream returns `MessageStorageState(…,
  superseded=bool(row["superseded"]))` and its query selects `SUPERSEDED_ORIGINAL_SQL AS superseded`. A superseded
  original (active=0, compacted=0, with a live twin carrying the same `message_uid`) was indistinguishable from an
  ordinary rewound row. Port now emits the field and the query selects the column, byte-for-byte.
- `spillover_reference` emitted `… WHERE {filter} LIMIT 20001` and truncated the row list to match. Upstream
  (`messages.py:744`) has **no LIMIT** and reads every matching row. A store with more spillover rows than the cap got
  a short reference set, so the media sweep would re-read the same rows indefinitely. LIMIT and the truncation removed.

Green: `w21_methodstoo_16216e`, `w30_messages_29cf8f_p1/p2/p3`, `w30_search_d40ff0_p2` (bake, record, sweep MATCH).


## F32 — an oracle that binds the REAL function instead of the seam can hang, not fail

`tool_result_processing_flow` stopped baking: the process sat for 6+ minutes at 100% CPU with no output, and was killed
by hand three times. The harness was innocent (168 cases in 1.0 s). The oracle had become non-terminating.

The live function is a heartbeat:

```python
from tools.context import is_thread_interrupted      # agent/tool_executor.py:614, INSIDE the body
try:
    while not stop_event.wait(interval):
        if is_thread_interrupted(worker_tid):
            return
        agent._touch_activity(label)
except Exception:
    pass
```

`tools.interrupt` had moved to `tools.context` (`hermes_agent/compat/moves.py`), and the oracle's stub answered for
`is_thread_interrupted` under a module nothing imports any more, so every case died `STUBHUNT_FAIL`. The repair bound the
**real** functions onto the new stub with `setdefault` — which fixed the import and broke the measurement:

- `setdefault` writes the attribute into the module `__dict__`, so the seam's `__getattr__` never runs again. The fixture
  scripts a RAISE on the import for the "module missing" case; that raise could no longer fire.
- With the raise swallowed, the reference ran the real `is_thread_interrupted(7)` — always `False` — while
  `stop_event.wait()` consumed an exhausted script (`None`, falsy). `while not None` never terminates. Not a failure: a
  hang, which reads as a broken toolchain rather than a broken oracle.

The seam must stay a seam. Correct form, and the one now in the oracle: register the attribute in the seam dict so
`__getattr__` still records and can still raise, and return a recording stub for the CALL:

```python
import_seam_module("tools.context", {
    "is_thread_interrupted": ("import_is_thread_interrupted", lambda r: stub("is_thread_interrupted")),
    ...})
```

Two general rules fall out:

1. **Never pre-populate an attribute a fixture can script.** `setdefault`, direct `__dict__` writes and module-level
   aliases all bypass `__getattr__`, so a scripted raise stops being reachable. Bind real behaviour by returning it from
   the seam factory (null script -> real function), never by removing the seam.
2. **A hang is an oracle fault until proven otherwise.** When an area stops baking with no output, run the harness and the
   oracle separately with hard timeouts and bisect by case count: `head -N in.out | oracle` located the exact case in four
   probes, and the C side was never implicated. Never kill-and-retry — the run is reproducible and the bisect is cheap.

Green after the repair: `tool_result_processing_flow` 168 cases in ~1 s, 1 mismatch remaining (a genuine
`_resolve_sequential_dispatch` divergence, not a stub artefact).

## F33 — the project-wide stub audit, and why the first three versions were wrong

`tests/audit_stub_coverage.py` answers, statically and in ~56 s, the question the bakes answer one area at a time:
*does every oracle's stub carry every symbol the code it drives imports?* Three cuts of it were wrong in instructive ways:

- **Version 1 matched `SRC = ...` only** and reported "0 gaps" across 2,518 oracles. It had resolved 77 targets.
  Measured idiom distribution in the repo: 827 `_QUARRY / "a" / "b.py"`, 364 `Q + "/a/b.py"`, 385 bare filenames,
  178 absolute literals, 47 `_quarry_src`, ~1,100 inline `extract("...")` calls with no `SRC` binding at all. A regex over
  one idiom measured one idiom.
- **Version 2 walked the whole live FILE** and reported 10 gaps in 2 areas. Nine were imports inside functions no oracle
  targets — the port never modelled them because no case reaches them. Restricting the walk to the functions the oracle
  actually drives left exactly one: `agent.terminal_approval_batch.take_prepared_call`, imported at
  `tool_executor.py:946` inside a driven function. That one was real and is now stubbed.
- **Version 2 also used the local alias** (`a.asname or a.name`), so `from model_tools import _LEGACY_TOOL_ALIASES as _lta`
  was checked as `_lta` and reported as a gap. The stub needs the imported name; the alias is the caller's business.

Current state: 1,802 of 2,518 oracles resolve a target, 0 proven gaps. The remaining 716 resolve nothing — they build
paths from variables the AST cannot fold — so they are a known blind spot, printed as such rather than counted as clean.
`0 gaps` means "no gap among the resolved", never "no gaps".


## F34 — "no script for <seam>" is a FIXTURE gap wearing a port bug's clothes

`api_server_runs_flow2` sat in the RAISE bucket with 7 of 98 cases red. Every one of them carried the same recorded
answer:

```
{"__raise__": "RuntimeError", "message": "no script for _error_response"}
```

Both sides were producing it — the oracle because its stub refuses to invent a value, the harness because it does the same.
That is the fixture saying nothing, not the port disagreeing: six cases drive the error branch of `_handle_skills` and none
of them scripted `_error_response`, so the branch was unreachable by construction and the area could never be green.

Seeding `"_error_response": {"status": 500, "message": "err"}` into those six cases turned the branch observable and the
real divergence appeared immediately: with an argument that should never have differed.

```c
json_set(fa, "skip_disabled", json_bool(false));
json_set(fa, "include_editorial", json_bool(true));   // the caller sends ONE argument
```

The reference is `skills = sort_skills(find_all_skills(skip_disabled=False))`
(`gateway/platforms/api_server.py:2385`). The port invented a second argument and set it to `true` — the value that
*includes* editorial skills, i.e. the opposite of the callee's default whenever that default is `False`. Nothing caught it
because the branch behind the missing seam never ran.

Two rules:

1. **A seam with no script is a hole in the case, not a defect in either side.** Before grading an area red, check whether
   its recorded answers are `no script for <name>`: that is the fixture declining to define the world. Add the entry, then
   re-measure — the number that appears afterwards is the first honest one.
2. **An unsupplied parameter is recorded as `null`, not omitted.** The oracle projects `kw.get(name)` for every parameter,
   so the port must emit the key with a null value. Dropping the key is a shape divergence, and filling it with a
   plausible-looking `true` is worse: it changes behaviour in the direction the caller never asked for.

Green: `api_server_runs_flow2` 98/98 (bake oracle_ok=1 -> RECORDED=1 -> sweep MATCH).


## F35 — a silent no-op on a GATE makes the port's correct call look invented

`photon_auth_flow2` had 25 of 256 cases red, every one at the same trace index:

```
trace[1] want={"name": "os.getpid", ...}
trace[1] got ={"name": "path.mkdir", "args": {"path": "/h", "parents": true, "exist_ok": true}, "ret": null}
```

The port looked like it was emitting a call nobody makes. It was the oracle that was wrong. `_save_auth`
(`plugins/platforms/photon/auth.py:71`) does:

```python
mkdir_under_hermes_home(path.parent)   # a dead profile home raises instead of coming back
```

The oracle had bound that helper with `ns.setdefault("mkdir_under_hermes_home", lambda *a, **k: None)` -- a silent
no-op -- so the reference recorded no event for it while the port modelled the mkdir and recorded one. A comment had
even been left explaining it was only there to stop a `NameError`.

That is the gate case the protocol warns about, and the comment is the tell: a helper that **raises on a dead profile
home** feeds a branch. No-oping it made the failure path unreachable, and then the port's faithful modelling of the same
call read as the defect. The fix is a recorded, scriptable seam on both sides:

- oracle: `NS["mkdir_under_hermes_home"] = lambda p: ctx.call("mkdir_under_hermes_home", {"path": str(p)})` bound per
  case, with the name added to `SEAM_NAMES` so a fixture that scripts it is not rejected;
- port: `pa2_call(ctx, "mkdir_under_hermes_home", {path})` instead of `path.mkdir {path, parents, exist_ok}`;
- fixture: the seam scripted as success on the 256 existing cases, leaving the raise path scriptable for a future case.

The oracle's own consistency check also had to stop demanding set equality between the C's seam names and its own: a seam
the oracle can serve but no current target calls (`FakePath.mkdir` is still bound) is not drift. It now fails only on a C
seam the oracle cannot answer.

Green: `photon_auth_flow2` 256/256 (bake oracle_ok=1 -> RECORDED=1 -> sweep MATCH).


## F36 — the reference imported from an INSTALLED Hermes, and the fixture baked that ImportError as the answer

Three areas in one stretch, all with the same signature and none of them a port defect:

**`web_git_flow` (24 cases).** `NameError: name '_git_argv0_unusable' is not defined`. The oracle carried a comment
saying that module-level import was "never called by the unclaimed targets" -- it was: `review_revert` calls it
(`hermes_cli/main_web_build.py:57`). It is a predicate that decides whether to REFUSE ("git is unusable"), and the port
models "never refuse", so `False` is the faithful binding. The refuse branch stays unseamed on both sides, which is a
coverage hole to open deliberately, not to paper over.

**`run_shutdown_flow2` (23 cases).** The port recorded `async_delegation.active_count` and the reference answered 0 with
an EMPTY trace. The oracle stubbed `tools.async_delegation`, but `gateway/run_shutdown.py:179` now does
`from agent.subagents.background import active_count` **inside a try/except that turns any exception into 0**. The stale
stub made the import raise, the except swallowed it, and the rename was invisible -- the same class as `tools.mcp_tool_*`.
Once the module was stubbed the next layer appeared: `_active_api_worker_count` reads
`sys.modules.get("gateway.platforms.api_server_runs")` and the extraction namespace had no `sys`.

**`tui_methods_misc_flow` (23 -> 0 of 227).** Two independent reference-fidelity defects:

1. The oracle set `sys.modules["hermes_cli"].__path__ = []`, so `from hermes_cli.codex_runtime_switch import
   runtime_flag_args` resolved to an **installed Hermes copy**
   (`AppData\Local\hermes\installs\<id>\...\workspace\hermes_cli\codex_runtime_switch.py`) that has no
   `runtime_flag_args`. Twelve cases recorded that ImportError as the EXPECTED answer. The submodule is now built from the
   quarry by AST, so it cannot drift.
2. `_SLASH_MIRRORS` is keyed by the BARE verb: `"reload": _mirror_reload_mcp`. The port matched `"reload-mcp"`, which
   inverted the pair -- `/reload` fell through to the early return while `/reload-mcp` ran a mirror the reference does not
   have. The port also dropped the `arg.split()[:1] == ["mcp"]` guard entirely, so it reloaded MCP for every `/reload`.

### The tooling gap this exposed (and closed)

`bake_all_oracles.py` validates but never writes an answer, and `record_expected.py` writes expectations from the
**harness** while flagging `RECORDED_RED` when the oracle disagrees. So a stale `out` yields a `sweep MATCH` that means
nothing: the expectation was captured from the side that was wrong. `tui_methods_misc_flow` sat at "MATCH" with 19
recorded answers still holding that ImportError.

`tests/rebaseline_out.py` closes it: it imports the oracle, calls the oracle's own `drive(func, case_in)` per case, and
rewrites `out`, printing every changed case. It refuses to run when the oracle exposes no `drive()` and when any case
errors -- a rebaseline must never invent an answer.


## F37 — OPEN: two real port gaps in `session_controls_flow2` (11 of 126 cases), named rather than baked

`session_controls_flow2` came in at 22 mismatches. Three were the oracle and are fixed:

- **`describe` (3 cases):** the port's `CAPS[]` stopped one row short of `gateway/session_controls.py:609`, advertising
  eleven capabilities where the reference advertises thirteen -- `client-identity-v1` and `client-activity-v1` were
  simply absent. (`tests/gateway/test_session_client_identity.py:178` asserts those two are required.) Fixed in the port.
- **`_resolve_response` (8 cases):** `resolve()` gained a third keyword:
  `resolve(frame, session_ok=entitled, answered=lambda session_id: seen(settler[-1], session_id))`
  (`gateway/session_controls.py:1024`). The oracle's double stopped at `session_ok`, so every case died with "got an
  unexpected keyword argument 'answered'". The callback is consumed only inside the real resolver, which neither side
  runs -- the settle decision is scripted -- so accepting and ignoring it is faithful, and the port already ignores it.

Two are genuinely the port and are **not** closed:

1. **The permission gate is missing (11 cases: 3 `submit`, 8 `close`).** Every control verb passes
   `self.authority.authorize(self.actor, ref, '<permission>')` before doing work -- `session_control` at
   `gateway/session_controls.py:724` and `:729`, `session_read` at `:735` and `:829`, `session_submit` at `:852`, `:875`,
   `:900`. `src/gateway/session_controls_flow2.c` contains **no `authorize` call at all**: the checks are dropped, not
   no-oped, so a denied permission cannot be observed by any case. This is a permission check, so closing it means adding
   the seam on both sides plus fixture scripts for the deny path -- not a one-line change.
2. **`close()` is behind a refactor.** The reference now does `forget(self)` -> early `_release()` when there is nothing
   to detach -> `teardown = asyncio.ensure_future(self._teardown())` -> `_TEARDOWNS.add` -> `await asyncio.shield(...)`
   with a `CancelledError` branch (`gateway/session_controls.py:1041-1056`), and `_teardown` is a separate method. The
   port's `sct2_close` still contains the old inlined body (sibling loop, detach, handed-back arming) with no
   `ensure_future` and no `shield`. It is the pre-split shape, so it must be relifted against the current `close` and a
   `_teardown` target added, or the two will keep diverging.

Left red on purpose: `record_expected.py` would have captured the harness's answers and produced a `MATCH` that means
nothing (F36). The area stays RED with the two causes above written down.


## F38 — three moved modules, one dropped redaction, and a `--only` that matches by PREFIX

**`run_notifications_flow2` (22 -> 0 of 137).** Two causes, both reference-side then port-side:

- `gateway/run_notifications.py:1761` imports `COMPLETION_OUTPUT_CHARS` alongside `transform_process_output`; the stub
  defined only the function, so completion-event cases died with a bare ImportError naming no module. The real value is
  `tools/process_registry.py:57` = 2000, the same number the port's own tail-trim uses.
- `gateway/run_notifications.py:1608/1617` import `restore_undelivered_completions` and `sweep_orphaned_completions` from
  **`agent.subagents.background`**, while the oracle stubbed `tools.async_delegation`. Same rename that hid
  `run_shutdown_flow2`. My first attempt stubbed `agent.subagents.async_delegation` -- a name that does not exist -- and
  the count did not move, which is the check that catches a guessed module home.
- Then the port: `_build_process_completion_event` redacted the command and the final output but **never the assembled
  text**, so the trace was one `_redact_gateway_user_facing_secrets` call short of the reference's three. The reference
  masks BEFORE cutting (`:1768`, "a window that starts inside a credential hides its prefix from the masker"), so the
  missing call was a redaction hole, not just a trace-order difference.

**`tui_methods_voice_flow` (20 -> 0 of 174).** The port imported `stop_listening` from `tools.wake_word`,
`is_voice_stop_phrase` from `tools.voice_mode_transcript` and `check_voice_requirements` from `tools.voice_mode`. The
reference imports `speech.wake_word.listener`, `speech.voice_mode_transcript` and `speech.voice.mode`
(`tui_gateway/methods_voice.py:333/414/740`). Three renames, one file, all visible in a single trace index.

### `--only` is a PREFIX

`bake_all_oracles.py --only tui_methods_voice_flow` also bakes `tui_methods_voice_flow2`, and
`record_expected.py --only` likewise recorded `tui_methods_voice_flow2` as `RECORDED_RED` while I was working its
neighbour. That writes a baseline captured from the RED side, which turns the next sweep into a meaningless `MATCH`.
The baseline was deleted (`.testbin/expected/tui_methods_voice_flow2.expected`) and the area is back to being honestly
unmeasured. When two areas share a prefix, bake and record BOTH and check the second's status before trusting either.


## F39 — CLOSED: `session_authority_flow2` 19 -> 0 of 121 (a missing restore, and a keyword the oracle never learned)

The first reading of the trace was wrong in a useful way. It looked like the port had stubbed a method (`_publish_pending`)
that the reference runs. Both sides actually stub it; the missing call was in **`receipt` itself**:

```python
async def receipt(self, actor, ref, admission_id):        # gateway/session_authority.py:827
    self.authorize(actor, ref, 'session:submit')
    ...
    from gateway.session_retirement import restore_retired
    restore_retired(self, ref.session_id)   # its drain's idle exit may have retired it during the read   :838
    live = self.sessions.get(ref.session_id)
    if live is None: raise AuthorityRefusal('not_found')
```

The port authorized, resolved the row, checked ownership -- and then looked the session up with **no
`restore_retired` first**, so a receipt polled while the drain was retiring the conversation answered as if the session
were live. That is a correctness bug, not a trace-shape difference. Added unconditionally before the lookup; the fixture
now scripts the seam on the 120 cases that can reach it.

The other 6 cases were the oracle: `admit_automation` gained a keyword-only `replay=None`
(`gateway/session_authority.py:547`) that the stub's lambda did not accept, so the reference died with
`setup_authority.<locals>.<lambda>() got an unexpected keyword argument 'replay'` while the port answered. The reference
forwards it explicitly (`replay=replay`), so it belongs in the seam projection even when a case passes nothing -- both
sides now emit `"replay": null`.

Lesson kept: a trace index that shows the port "seam-ing a method" is worth reading twice -- here the seam was correct and
the divergence was one missing call inside a *different* function, two frames up.
## F40 — the `agent.completion_notices` PACKAGE (and two more moved modules)

`run_notifications_flow` (20 -> 0 of 115), plus its siblings `run_notifications_flow2` and `flow3` now green:

- `_settle_durable_claim` does `import agent.subagents.background as _ad; getattr(_ad, fn_name)(...)` inside
  `try/except: logger.log(...)` (`gateway/run_notifications.py:1107-1113`). With that module absent from `sys.modules`
  the import raised, the except logged, and the reference recorded a DEBUG LOG where the port recorded the call. The
  stub now registers `agent.subagents.background` with the four claim functions, and `install_stub_modules` grew
  three-level support (`agent.subagents` as a real package object with `__path__ = []`).
- the notice helpers moved into a package: `from agent.completion_notices.rendering import ...`
  (`:166/722/1278/1399`). Stubbing `agent.completion_notices` alone still fails -- `rendering` must be a registered
  submodule too. Only the three functions this area seams are bound; `process_completion_display_text` belongs to a
  function the area does not port and binding it raised `KeyError` because no recorder exists.


## F41 — seam names must be the reference's names (`cli_py_flow`, 19 -> 0 of 191)

Four defects, three of them in the instrument:

1. `hermes_cli.commands` was stubbed to answer only `COMMANDS` and raise `AttributeError` otherwise, so
   `from hermes_cli.commands import registered_command_key` (`cli.py:1217`) died as an ImportError against a module with
   **"(unknown location)"** -- the marker of a stub, not a real module. `registered_command_key` and
   `normalize_command_name` are now extracted from the quarry by AST, so the exact-first / case-insensitive / `_`-vs-`-`
   rule is the reference's own instead of a hand-copy.
2. `_quick_command` is a **mixin** method (`hermes_cli/cli_info_mixin.py:522`), not a `cli.py` target, so the oracle's CLI
   double had no such attribute. It is pure over `self.config` and is now modelled exactly -- including being
   **null-unsafe on purpose**: the reference is `self.config.get("quick_commands", {}) or {}`, and an `or {}` guard in
   the oracle made it more forgiving than the code it stands in for, hiding the branch the port raises on.
3. The port called the seam `gateway_plugin_commands.lookup`; the module has no `lookup` -- the function is
   `resolve(cli, name)` (`gateway_plugin_commands.py:242`). A wrong seam name is not cosmetic: it makes an
   `AttributeError`/"no such attribute" look like a port defect and sends the next reader after the wrong function.
   Renamed on both sides (89 fixture rows).
4. The port never called `resolve_command` at all in `_expand_slash_prefix`, so it skipped the whole
   `registered.gateway_only` branch (`cli.py:1361-1367`) -- a real command that this CLI does not run was expanded as a
   prefix guess instead of being answered as messaging-only. Ported, with `messaging_only_line` + `cprint`.

Fixture correction: one case scripted `{"plugin": 1}` as resolve's answer. `resolve` returns the NAME (str) or `""`/None,
never a dict, and the reference's `f"/{plugin}"` turned it into `"/{'plugin': 1}"`. It only looked right because the port
ignores the returned value and reuses the typed base command -- a divergence worth closing with a case where the resolved
spelling differs from the typed one (e.g. `report_now` vs `report-now`).


## F42 — mixin reporters and the moved interrupt probe (`w32_clituirunt_1dc8f7` 20->0, `w20_provider_9c3993` 20->0)

**`w32_clituirunt_1dc8f7`.** Every slash case died with
`AttributeError("'Fake' object has no attribute '_sync_program_resume'")`. The bodies under test are real (the Fake is a
plain attribute bag over the TUI mixin), and that mixin calls three **other mixins'** reporters unguarded:
`_sync_program_resume` (`cli_tui_runtime_mixin.py:189`), `_sync_program_status` and `_clear_program_status` (`:196/:197`).
Each early-returns for a non-interactive stdout -- which is every case here -- and the port models none of them, so they
are declared as no-ops **on the Fake class** (not per case, which lets a case silently opt out), together with the
`_program_resume` reporter object they touch (`clear`/`keep`/`sync`, `active = False`). 20 -> 0 of 46.

**`w20_provider_9c3993`.** The oracle stubbed `tools.interrupt.is_interrupted`; the shared web helper now does
`from tools.context import is_interrupted` (`plugins/web/_common.py:33`). The import raised inside `_guarded`, the outer
`except` logged "Keenable search error: No module named 'tools.context'", and every case compared a failure dict against a
real result. Same module move as `run_shutdown_flow2` / `run_notifications_flow2`, third occurrence this session.

`is_interrupted` is pinned **False**, and that is a documented hole rather than a silent choice: the port
(`src/plugins/web/keenable/provider.c`) has no interruption concept at all -- there is no seam to script and no branch to
compare. Pinning it keeps the comparable surface (request/response shapes) honest; closing it means porting `_guarded`'s
interrupted return, which is a separate piece of work.


## F43 — the permission gate, ported for `submit` (F37 item 1, partially closed)

`session_controls_flow2` was 22 red; it is now 8, and every remaining case is `close`. What changed:

- **`authority.authorize` is bound** in the oracle (`rec`, not `arec` -- `authorize` is a plain method, and an async
  recorder left a coroutine unawaited so the gate silently never ran and every case compared against a RuntimeWarning
  path).
- **The port now enforces it on `submit`** (`session_controls.py:852`), in the reference's ORDER: `submission()` first,
  then the gate, then `await continue_if_inbox(self, ref)`, then `authority.submit`. Getting the order wrong is not
  cosmetic -- it changes which side effects a refused submit has already performed.
- `gateway.session_inbox.continue_if_inbox` had to be stubbed **async** (`arec`): the reference awaits it, and a sync
  recorder returned `None`, producing "'NoneType' object can't be awaited".
- The state projection had to stop dumping **callables**: a seam bound onto a double is a method, and projecting it put
  `"<function rec.<locals>.f at 0x...>"` into every case's state with a per-run address.

Still open, unchanged: `close()` is the pre-refactor body (no `ensure_future`, no `shield`, no separate `_teardown`), and
the oracle's asyncio double has no `ensure_future`/`shield` either -- so the 8 remaining cases cannot even reach a
comparable state. Both halves are needed together, which is why this is a job for a dedicated pass rather than an
opportunistic edit.


## F44 — keyword-only flags, and a branch the port conflated (`gateway_agent_cli_flow` 17->0, `gateway_enroll_flow`
18->0, `doctor_tools_flow2` OPEN)

**`gateway_agent_cli_flow`.** `usage_warm_until` was bound by `from hermes_cli.gateway_connection import
usage_warm_until`, which CANNOT work: `hermes_cli` is a stub package (`__path__ = []`), so the submodule import raises and
the binding silently never landed -- the reference then died with `name 'usage_warm_until' is not defined` on 12 cases.
Extract it from the quarry source by AST instead. Two more layers behind it:

- extracted **methods** do not share the module dict, so a binding made on `ns` stays invisible to them. Bridge only the
  names each code object actually LOADS (`co_names`) and its globals lack -- propagating everything shadowed builtins
  (`print`) with recorders and turned every print into "no script for print".
- the port never stored `prompt_cache_warm_until` at all. The reference keeps it from `usage_warm_until(usage)`: a
  complete dict with no end means "unknown now" and REPLACES an older end, while a dict that says nothing leaves it
  alone. A viewer that never learns this cannot render the cache state.

**`gateway_enroll_flow`.** `profiles_to_serve` gained keyword-only `include_run_elsewhere`
(`hermes_cli/profiles.py:1098`). Two call sites differ -- `gateway_multiplex_mode.py:173` asks with all three flags, `:340`
asks with two -- and the port asked with two in BOTH. A double that always projects the key records a `False` the caller
never sent, so the double takes `**kw` and records only what was supplied; the port now passes `include_run_elsewhere=True`
where the reference does.

**`doctor_tools_flow2` (18, OPEN).** `NameError: inspect_git` -- and the real finding is a conflation:
`_check_git_and_rg` is `_pm_staged_command("git")` -> else `inspect_git(cached=False)` -> `.executable` /
`.status == "clt_stub"` (`hermes_cli/doctor_tools.py:186-201`). The port calls `_doctor_tool("git")` for both halves, so
neither the staged-command branch nor the git resolution exists in C, and the `clt_stub` warn/info pair is missing. That
is a re-port of the function, not a stub fix, and `inspect_git` itself pulls `_locate_git`, `GitResolution`,
`is_usable_git_executable` and `_CltGitCache` (`hermes_platform/resolver/git.py:237`).


## F45 — OPEN: three areas whose port sits at a different abstraction level than the reference

These are red for a reason a stub cannot fix, recorded so the next pass starts from the diagnosis rather than from the
symptom:

1. **`tui_dispatch_flow` (15).** `_tui_enter_inline_command` is a THIN DELEGATOR:
   `return enter_inline_command(self, event, text, has_images)` (`hermes_cli/cli_tui_mixin.py:1452`), and the real
   function walks `_ROUTES` -- `(predicate_name, route)` pairs -- calling `getattr(cli, predicate)(text, has_images=...)`
   and then `run(cli, event, text)` (`hermes_cli/cli_tui/inline_commands.py:43-52`). The oracle extracts the delegator,
   whose globals have no `enter_inline_command`, hence `NameError`. The port models the route TABLE at one level down (a
   fixed chain of four `self._should_handle_*_inline` seams followed by `self.process_command`). Making the two meet means
   either running the real `_ROUTES` (and its route bodies) on both sides, or declaring the route table itself a seam --
   modelling it in the oracle would be circular and would measure the model, not the reference.
2. **`doctor_tools_flow2` (18).** Port conflates `_pm_staged_command("git")` with `_doctor_tool("git")`; see F44.
3. **`setup_flow2` (15).** `cannot import name '_load_auth_store' from 'hermes_cli.auth' (unknown location)` -- and the
   real import site is `agent/credential_pool.py:43`, reached from the wizard through the pool. The port seams
   `get_active_provider` only (`src/cli/setup_flow2.c:89`), so the credential-pool read the wizard performs has no
   counterpart. Binding `_load_auth_store` in the oracle alone would make the reference answer from a store the port
   never reads.

The pattern worth naming: `(unknown location)` plus a name the module "should" have means the oracle is missing a stub
entry; `(unknown location)` plus a *chain* means the layer under test is not modelled at the same depth on both sides.


## F46 — a claim list is not a dependency list (`prompt_cache_clock_flow2` 16 -> 6, OPEN on 6)

The oracle's `PORTED` list holds the 40 defs this area CLAIMS, and the extractor binds exactly those. But several claimed
defs CALL helpers the list omits, and the extracted body then referenced an unbound name:

- `request_write_tier` -> `_payload_tier` (`agent/prompt_cache_clock.py:563` -> `:574`) -- 10 cases;
- `stored_cache_window` -> `_stored_window` (`:727`) -- 5 cases.

Both raised a BARE `NameError` (no message), which reads exactly like a port defect and is why the area sat at 16. Adding
the two helpers to the list took it to 6. The rule: for every claimed def, the names it LOADS that are also module-level
defs in the same file must be in the list, or bound as a seam -- compute that set with `ast` instead of eyeballing:

```python
need = {n.id for name in PORTED for n in ast.walk(by[name])
        if isinstance(n, ast.Name) and isinstance(n.ctx, ast.Load) and n.id in module_defs and n.id not in PORTED}
```

That is how the remaining six were found to be a different problem: `prompt_cache_is_cold` imports
`agent.prompt_cache_lifecycle.warmer.cache_touch_snapshot` (`:838`), a submodule the oracle never registers -- so it
raises `ModuleNotFoundError` with an empty trace while the port's own model of the same reading (seams `agent_interface`,
`current_generation`, `normalize_route_base_url`) answers. Registering `.warmer` with a recorder would ADD an event the
port does not emit; the two sides have to agree on whether `cache_touch_snapshot` is a seam or an inlined read before this
area can close.


## F47 — a pinned constant, a missing dataclass field, and in-function imports the oracle never registered

**`w26_configvers_b21168` (15 -> 0 of 26).** The port pinned `W26_CONFIGVERS_B21168_LATEST 54` in
`include/noc_w26_configvers_b21168.h` while `hermes_cli/config_defaults.py:2663` says `"_config_version": 55`. A missing
or unstamped `config.yaml` therefore read as `(54, 54)` where the reference reads `(55, 55)` -- and a file stamped 55
looked NEWER than the build that must read it. The macro is now overridable (`#ifndef`) and carries the source line, because
this value has to be re-derived whenever that line moves.

**`w20_telegramov_43149b` (16 -> 0 of 16).** Every case differed by one field: the oracle's `SendResult` stand-in lacked
`link_fallback`, which upstream added at `gateway/platforms/base.py:1582` and the port already emits. Two things were
needed and only the first was obvious: the field on the stand-in, AND the field in the projection dict that builds the
compared answer (`asdict` order: between `continuation_message_ids` and `error_kind`). A dataclass field nobody projects is
invisible.

**`matrix_adapter_flow8` (15 -> 0 of 105).** Four separate unregistered dependencies, each one an in-function import the
port models as a seam:

- the three mautrix imports (`from mautrix.crypto import OlmMachine`, `...store.asyncpg import PgCryptoStore`,
  `...util.async_db import Database`) -- registered as stub modules bound to the seam recorders, since the fixture scripts
  `OlmMachine` / `PgCryptoStore` / `Database.create`;
- `mkdir_under_hermes_home(self._store_dir)`, bound nowhere, raised NameError INSIDE the crypto-setup try/except, which
  maps ANY exception to `phase = "import"` -- so the reference answered `e2ee_setup_failed{phase:"import"}` while the port
  answered with the mkdir result. Its projection must also match the port's arg shape
  (`{parents: true, exist_ok: true}`, not `{path: ...}`);
- `from utils.url_safety import is_safe_url` -- a seam in this area, but the module is not on this box;
- `named_profile_home(...)` from `hermes_constants`, absent here, killed the recovery-key writer with NameError. Pinned
  falsy **on purpose**: the port models only the `else` branch (`path.parent.mkdir`), so the named-profile branch is a
  documented hole rather than something the binding pretends to test.

The generalisation: when the reference swallows exceptions into a PHASE or a fallback answer, an unbound name inside that
try block is indistinguishable from the code under test failing -- the trace shows the fallback, not the NameError. Binding
every name the block can touch is the only way to see the real behaviour.


## F48 — three ways an oracle stops seeing the code it claims to measure

**`w15_pluginsset_b71c40` (14 -> 0 of 22).** `hermes_cli/plugins_settings.py` became a PACKAGE
(`plugins_settings/{__init__,fields,cli}.py`). The oracle still loaded the path, the package's `__init__` re-exported the
public names, and everything looked fine -- but `save_plugin_settings.__globals__` is **fields.py's** dict, so patching
`live._manifest_config_schema` on the `__init__` module changed nothing and the real manifest reader ran: the case whose
schema the fixture supplies answered `ValueError: 'a' is not declared in the plugin's config_schema`. Then the 9
`field_type` cases died on `module 'plugins_settings_live' has no attribute '_field_type'`, because a private helper is
not re-exported either. Fix: take the seams AND the privates from the defining module's namespace
(`FG = live.<public>.__globals__`), not from the loaded entry point. A package split is invisible to a `spec_from_file_location`
oracle until a private or a seam is involved.

**`w25_auth_b05ad0` (14 -> 0 of 18).** `_nas_request` does `import httpx` **inside the function**
(`plugins/model-providers/google/account_auth.py:31`), so the oracle's `hc.httpx = <recorder>` attribute was never
consulted: real httpx answered, the real portal returned 4xx, and all 14 cases recorded `solstice_broker_failed` whatever
the fixture said. An attribute stub only reaches code that does `from x import y` at module import time; an in-function
`import x` reads `sys.modules`. The recorder now goes into `sys.modules["httpx"]` behind a proxy that falls through to the
real module for every other attribute -- and it imports httpx first, because a `sys.modules.get()` guard that is `None`
skips the installation silently. With the transport recording, the residual diff was the projection: the oracle stripped
`BASE` (a long prefix) from the URL, so it compared a full URL against the port's host-relative path. Strip the **origin**
(`urlsplit(url).path`), not a prefix that merely contains it.

**`w29_status_6b0cd0_p1` (14 -> 0 of 44).** The `hermes_constants` stub exported two functions and the reference imports
`PROFILE_ID_RE` from it; `from hermes_constants import PROFILE_ID_RE` then failed with `(unknown location)` -- the stub
answered, not a missing module -- and every `is_key` case died. The pattern is copied from the reference
(`hermes_constants.py:415`, `^[a-z0-9][a-z0-9_-]{0,63}$`) rather than retyped from memory.


## F49 — doctor_tools: a seam named after the wrong function, and three imports the oracle could not see

**`doctor_tools_flow2` (18 -> 0 of 109).** Four separate causes, three of them instrument faults:

- **A seam carrying a neighbouring function's name.** `src/cli/doctor_tools_flow2.c:1060` called
  `resolve_whatsapp_bridge_dir`; the reference calls `locate_whatsapp_bridge_dir(project_root=PROJECT_ROOT)`
  (`hermes_cli/doctor_tools.py:471-472`) — two different functions in the same module. The oracle stubbed the same wrong
  name, so the reference hit `except Exception` and silently fell back to `PROJECT_ROOT/"scripts"/"whatsapp-bridge"` while
  the port recorded a seam call: the traces differed by exactly one event and nothing else. Renamed on all three layers
  (C, oracle, 7 fixture keys). The reference passes `project_root` as a KEYWORD; the port passes no arguments, which the
  comparison cannot see today — noted, not fixed.
- **`inspect_git` moved.** `from hermes_platform.resolver.git import inspect_git` (`doctor_tools.py:16`); the oracle never
  bound it, so `_check_git_and_rg` died with `name 'inspect_git' is not defined` after its two tool-path lookups. Bound to
  the `safe_which` recorder (the seam the port models the probe with) and wrapped in the two attributes the caller reads.
- **A swallowed import.** `_check_lightpanda` starts with `from browser.lightpanda import (...)` inside
  `try/except ImportError: return`, so on this box the reference answered `{}` with an EMPTY trace for all six lightpanda
  cases while the port ran the engine check. Registered the module the reference imports from, with the four names bound.
- **A constant stubbed as `""`.** The hint row on the "selected but binary missing" branch is
  `LIGHTPANDA_INSTALL_HINT` verbatim (`browser/lightpanda.py:26`), so the empty placeholder compared `""` against real
  text. The literal is taken from the reference file, not retyped.

Also closed by measurement, not by code: `w32_clituirunt_1dc8f7` (20), `w30_base_0c99d4_p2` (20) and `w20_provider_9c3993`
(20) were green at the oracle level and red only against stale expectations — re-recorded, swept MATCH. Their reds were
instrument ageing, not port defects, and saying which is which is the point.


## F50 — tools_config: the plugin-toolset fallback branch is unmodelled in C (CLOSED 2026-11-28, 5 -> 0 of 115)

**`tools_config_flow2` 14 -> 5.** The oracle was blind twice: `_resolve_preset` (tools_config.py:515) was extracted
nowhere, so `_composite_toolsets` died on a NameError, and fixing that exposed the next helper (`_left_core_core_bundles`)
and then a `toolsets` stub registered twice -- the second `mod("toolsets", ...)` silently replaced the first and dropped
`RETIRED_CORE_BUNDLES`, which is why the import kept failing after the attribute was "added".

The oracle now closes over every module-level def the claimed functions **load** but do not claim, transitively
(`co_names` against the module's `def` table). Naming helpers by hand cost one round trip per helper here — three in a row.

What remains is a **port gap**, not an instrument fault. `_plugin_toolset_default_platforms` (tools_config.py:186) falls
back to

```
from hermes_cli.plugins import get_plugin_toolset_default_platforms_nowait
return get_plugin_toolset_default_platforms_nowait()
```

whenever `_projected_plugin_toolsets()` is None, and `_plugin_toolset_view` (tools_config.py:195) does the same with
`get_plugin_toolset_view_nowait` (line 203). `grep -rn 'plugin_toolset_default_platforms' src/cli/tools_config_flow2.c`
returns **zero hits**: the port inlines a default-platforms map instead of calling the registry, so on the five cases that
take the fallback branch the port answers from its own table and records nothing while the reference calls the seam.

Clearing it needs all three layers, in this order: (1) port the branch in C with the seam, (2) script
`get_plugin_toolset_default_platforms_nowait` / `get_plugin_toolset_view_nowait` in the fixture for every case that
reaches it, (3) a case whose `_projected_plugin_toolsets()` is None AND whose registry answer differs from the inlined map,
so an implementation that ignores the seam cannot pass.


### F50 closed

Ported `tc2_plugin_toolset_default_platforms` (the `_projected_plugin_toolsets()`-else-registry branch, seams
`gateway_plugin_toolset_platforms` / `get_plugin_toolset_default_platforms_nowait`) and -- the part that mattered --
**the platform membership test the port had dropped**: `platform in scoped.get(pts, {platform})`. Without it a plugin
toolset registered with `default_platforms=["discord"]` was enabled on telegram, which is a behaviour bug, not a trace
difference. One new fixture case (`default-platforms excludes a toolset`) fails if the port ignores the seam.

Two traps on the way: the fixture's seam entries have to be **specs** (`{"ret": {...}}`), because an oracle's recorder
reads `entry.get("ret")` and a bare `{}` therefore means "ret: None" -- which surfaced as
`'NoneType' object has no attribute 'get'` from inside the reference; and the file needed a forward declaration because
the flow is transcribed in reference order, so `_projected_plugin_toolsets` is defined 300 lines after its first caller.

## F51 — tui dispatch: five routes, the port had four (CLOSED, 15 -> 0 of 132)

Two real port gaps behind 15 reds:

- **The closers name.** `_tui_handle_ctrl_c` passes `("_gateway_command_waits", lambda: stop_newest_wait(self))` -- a
  LIST of waits (cli_tui_mixin.py:939). The port emitted its internal singular state name, so every ctrl-C trace that
  reached that superset differed by one character in a name the UI canceller has to match.
- **The fifth inline route.** `hermes_cli/cli_tui/inline_commands.py:34` now has five routes; the port implemented the
  four built-ins and stopped. A plugin command registered `busy_policy="dispatch"` was therefore QUEUED instead of run
  beside the turn (#75221's whole point). Ported the predicate + `self._run_plugin_command_beside_turn` seam.

The oracle needed both halves of the same drift: the inline router **moved out of the mixin** into
`hermes_cli/cli_tui/inline_commands.py`, so `enter_inline_command` was unbound (every case that reached the mid-turn slash
routes died with `name 'enter_inline_command' is not defined`), and the double implemented four of five predicates, so the
real `_ROUTES` loop then raised `AttributeError` on `_should_handle_plugin_command_inline`. Binding the REAL function
(its module globals carry the route table) rather than re-implementing it is what made the missing route visible.

## F52 — setup: the first-time power menu was restructured upstream (OPEN, 14 of 177)

`setup_flow2` went 15 -> 14 by making two hand-listed stubs whole (`hermes_cli.auth` and `hermes_cli.setup_quick` are now
the real module namespaces with the seams layered on top; the stub was one symbol short three times running:
`_load_auth_store`, `first_run_power_rows`, `cfg_get`). The remaining diff is a **real port gap**: the reference's
first-time branch now builds its menu from `setup_quick.first_run_power_rows(config, imported_from)`
(`hermes_cli/setup.py:740-742`) and prompts **"How do you want to power Hermes?"**, while `src/cli/setup_flow2.c:1187`
still prompts the older **"How would you like to set up Hermes?"** with the pre-`power` label list. That is a restructured
first-run flow, not a string fix: it needs the power-rows table, the `_FIRST_TIME_MODES` tail, the index split
(`pick < len(power)` selects a power row, otherwise a mode), and fixture cases for both halves. Left red on purpose.


## F53 — handoff: the spawn registry moved, and an empty dict read as "not a subagent" (CLOSED, 13 -> 0 of 17)

`w20_processreg_37cba9`'s oracle stubbed `tools.delegate_tool_registry`, but `handoff_process` imports
`from agent.subagents.registry import _active_subagents, _active_subagents_lock`
(`tools/process_registry_handoff.py:16`). The real (empty) quarry registry answered instead, `record` was None on every
case, and the reference returned **"handoff is only available to a running subagent with a live parent; you are not one."**
while the port -- reading the scripted world -- handed the process off. The stub now registers the same objects under both
names (alias, never a copy: the recorded seam names and the shared dict have to stay identical).

The lesson is the same one that keeps recurring: a stub is keyed by the module path that existed when it was written, and
a moved module keeps grading `DIFF` because the real module answers with believable defaults.

## F5 (CLOSED) — account_usage_nous: the failure classification the port never had

`account_usage_nous_flow2` 14 -> 0 of 144. Two gaps, both in `build_credits_view`:

- The `except Exception` path returned the clean `not_logged_in` view. The reference returns
  `CreditsView(logged_in=False, failure=classify_billing_lookup_failure(exc))` (`agent/account_usage_nous.py:415-417`) --
  an outage is not a logout, which is the entire reason the field exists. Ported the classifier by TYPE and status only
  (`hermes_cli/nous_billing.py:105`: AuthError -> its `retryable` flag; BillingAuthError -> recurse into an AuthError
  cause else rejected; HTTPError 401/403 -> rejected; BillingError/HTTPError -> retryable; terminal answer retryable),
  walking `__cause__` rather than reading any message text.
- The `account.source == "error"` branch was missing entirely (`agent/account_usage_nous.py:422-424`): a failed lookup
  keeps `logged_in` but carries no balance, so the port answered with a clean logout and a `$0`-shaped view.

Then the residue was the `CreditsView` dataclass itself: `__init__` and `__repr__` both dropped the `failure` field. A
projection that omits a field the dataclass declares is a missing key on EVERY case -- 13 of them here -- and the file
already carried a "not ported yet -- see F5" comment where the field was set to null unconditionally.


## F54 — two more `DIFF`s that were the reference moving, not the port failing (CLOSED)

**`cli_gaps_revive1` 14 -> 0 of 186.** `KeyError('is_valid')` -- from *inside* the oracle -- is the signature of a table
entry pointing at a file that no longer defines the symbol. `tools/browser_supervisor_capture.py` became
`browser/supervisor_capture.py` (commit `55866ee0fb`, "browser sessions, launcher and supervisor move from tools/ to
browser/"), where `is_valid` and `_invalid` are METHODS on the capture object (`browser/supervisor_capture.py:46/52`).
The stale path made the extractor skip both and every case died before it ran. A `KeyError` naming a symbol is not
"the oracle crashed": it is the move table being out of date.

**`w28_webserverd_919ecc_p1` 13 -> 0 of 82.** `normalise_theme` differed in exactly one string:
`"Mona Sans", system-ui, ...` vs `system-ui, ...`. The reference keeps ONE constant,
`_THEME_DEFAULT_TYPOGRAPHY["fontSans"]` (`hermes_cli/web_server_dashboard.py:363`); the port carried **four copies** of the
default stack -- three literals in `web_server_dashboard.c` (lines 429, 621, 825) and a macro in `web_server_themes.c` --
and they drifted from the reference independently. The macro now lives in `include/web_server_themes.h` and all four sites
use it, so the next upstream change to that stack lands in one place.


## F55 — gateway_runtime_attach: the "served elsewhere" gate the port never had (CLOSED, 13 -> 0 of 33)

`attach_gateway` opens with

```
if (refused := run_elsewhere_verdict(home)) is not None:   # hermes_cli/gateway_runtime_attach.py:107
    return GatewayAttach(refused)
```

-- a home served by another profile's owner is refused BEFORE any discovery, so a client never launches a second daemon
for a home that already has one. `grep -rn run_elsewhere_verdict src/` returned **zero hits**: the gate was absent, and
the oracle's `hermes_cli.gateway_runtime` stub did not export the symbol either, so the reference raised ImportError on
every case and the area could not be measured at all.

Fixed the same way the skill demands for an unexercised branch: the C gate, the oracle binding, and a fixture case
(`refused_elsewhere_gate`) whose verdict is non-null -- so an implementation that ignores the gate now fails. Without
that third piece the area goes green either way, which is how F11/F13/F14 sat undetected.

One wiring trap: `refused` is a sibling of `receipts` on the case input, not a receipt kind -- the verdict is computed
from the HOME before any discovery names a receipt, so looking for it inside `receipts` silently misses it.


## F56 — the inbound busy fast-path was missing four steps and one argument (CLOSED, 14 -> 0 of 166)

Every one of these was a call the port simply did not make, and every one hides behind a fail-soft reference or a
suppressed import, so each graded as an ordinary value diff:

1. **`self._mute_drops(event)`** -- `_hm_estop_gate` returns `""` for a muted chat instead of the "Paused." notice
   (`gateway/run_inbound.py:298`). The port jumped straight to the heartbeat check, so a `/mute`d conversation still
   received the pause notice on every turn. The method lives on the SLASH-COMMANDS mixin (`gateway/slash_commands.py:751`)
   while the inbound mixin calls it on the composed runner -- which is why the class under test does not define it and the
   oracle raised `AttributeError` only when that branch was reached.
2. **`retired_command_notice(name)`** -- a renamed command is answered mid-run with its one-line notice instead of being
   queued as the next turn (`run_inbound.py:666-667`). The port had no retired-name lookup, so `/old_name` sat in the
   queue and ran later as literal text. The call is UNCONDITIONAL (the walrus is inside the `and`, but `_evt_cmd` may be
   `None`); guarding on truthiness shifts every later trace index and looks like a value diff.
3. **`self._slash_access_reply(source, name, args)`** -- the port called `self._check_slash_access(source, name)`: a
   different NAME with one fewer ARGUMENT. The args matter: per-command rules are judged on them, so a gated sub-command
   with arguments was allowed while an agent was busy. (F49 was the same fault on a different seam.)
4. **`retired_command(cmd)`** -- `_recognized_cmd = _cmd_def.name if _cmd_def else retired_command(cmd)`
   (`run_inbound.py:353`). Without the fallback a retired command was written to `.update_response` as if the user had
   typed it.
5. **`self._hm_busy_plugin_command(event, source, cmd)`** (`run_inbound.py:686-688`, defined on the
   run_inbound_hooks mixin at `run_inbound_hooks.py:320`) -- a plugin command registered with a busy_policy runs mid-turn.
   The port had no such step, so it was queued as plain text and answered a whole turn later.

Two oracle-side faults of the same family, both of which made the reference answer falsely:

- `EventDouble` had no `get_command_args`, so the reference raised `AttributeError` at the new gate and the trace stopped
  before it -- the port looked correct because it never asked.
- the `hermes_cli.commands` stub exported `resolve_command` and `retired_command_notice` but **not** `retired_command`.
  The reference imports both names in one statement wrapped in `suppress(Exception)` (`run_inbound.py:352`), so a missing
  second name raised ImportError, the whole block was skipped, `_recognized_cmd` stayed `None`, and every `/new` sent to a
  pending update prompt was recorded as the update ANSWER. A suppressed import cannot report itself; only the fixture's
  traces did.

Three fixture cases were added to make the gates falsifiable -- `muted_chat_gets_no_pause_notice`, 
`retired_command_answered_midrun`, `plugin_command_runs_midturn` -- each asserting the answer that differs from the
fall-through path, so deleting any of the five steps turns the area red.

One harness detail: this oracle treats a list io entry as a SCRIPT (cursors), so a seam that legitimately RETURNS a list
must be wrapped as `{"__script__": true, "ret": [...]}`, otherwise the first element is handed back as the whole value.


## F57 — held routes survive a deletion, so the deleted conversation comes back (CLOSED, 14 -> 0 of 149)

`remove_by_session_id` / `remove_by_profile` / `purge_profile_routing` all delegate the actual drop to

```
def _drop_routes_locked(self, keys):            # gateway/session_persistence.py:124
    held = getattr(self, "_unparsed_routes", None) or {}
    for key in keys:
        self._entries.pop(key, None)
        held.pop(key, None)
```

-- the LIVE index AND the held rows. Held rows are routes whose platform plugin is not registered yet; they are written
back by the next full save, so a key dropped only from `_entries` **outlives its removal** and the deleted conversation
returns (#42422). The port had no `_unparsed_routes` concept at all (`grep` = 0 hits) and dropped from `_entries` only.
`_route_keys_for_sessions_locked` (`:117`) likewise walks both indexes, so the COUNT was wrong too, not just the state.

Fixed in three places (`remove_by_session_id`, `remove_by_profile`/`purge_profile_routing`, and the rekey path) with two
new cases whose expected count includes the held row (`held_route_dropped_too`, `purge_drops_held_routes`) -- without
them the area goes green with the bug in place, because no existing fixture had a held route.

The oracle-side half: `_drop_routes_locked` and `_route_keys_for_sessions_locked` are REAL methods of the persistence
mixin, not seams -- the reference calls them on `self` and they record nothing, so the double must implement them
faithfully (pop from both dicts) instead of raising `AttributeError`. Adding them turned 14 `RAISE` cases into
`changed=0`: every recorded expectation was already correct; only the harness could not run the reference.


## F58 — bytes that verify are not a runnable binary: the host-glibc gate (CLOSED, 13 -> 0 of 328)

`BinaryPackage.verify` (pm/packages.py:102) is

```
reason = self._binary_reason(binary, entry, target) or self.native_abi_reason(target)
```

The port checked bytes and went straight to the smoke probe. `native_abi_reason` (pm/package.py:106) is the *execution
eligibility* half: it compares the package's `minimum_glibc[target]` floor against `os.confstr("CS_GNU_LIBC_VERSION")` on
the native target only, and answers "cannot determine host glibc version: ..." when the libc is not glibc or the version
does not parse. `grep -rn glibc src/pm` was empty -- the port had no such concept anywhere, so a native package built for
a newer libc installed on an old host and only failed at exec time (or hung on the probe) instead of being refused with a
reason the installer can act on. The same gate is used by `pm install --check`, `pm doctor` and the update driver
(pm/install.py:144/225/492/648, pm/client.py:35, pm/cli.py:473), so it was missing from six call sites, not one.

The method reads HOST facts, so the fixture must script it (`native_abi_reason: null` means "host is new enough"), and the
new case `host_glibc_below_floor` asserts the reason is returned BEFORE the probe -- an implementation that skips the gate
runs the probe and answers "" or an exec error.


## F59 — a failed command compressed with no hint of what failed, and three harness traps (CLOSED, 13 -> 0 of 98)

`terminal_stub` moved to `agent/context_compressor_prune.py:32` and `_sum_terminal` is now a one-line delegation to it.
The stub does three things the port's transcription did not:

1. **re-counts the lines from the decoded `output`** (`_json_dict(content)["output"].splitlines()`), because the JSON
   envelope has no literal newlines -- the passed `line_count` is only the fallback;
2. pluralises (`1 line` vs `N lines`);
3. appends **` | last: <last non-empty output line>`** for a failed command, truncated to
   `min(120, _PRUNE_MIN_CHARS - 1 - len(stub) - len(" | last: "))`, only when the exit code is neither `?` nor `0`.

So the port turned a failed command into "exit 1, 1 lines output" and dropped the one thing the post-compaction agent
needs -- which command output it was. `_sum_delegate_task` had the same shape (`delegate_stub` calls `_cc()` helpers).

Three traps, all worth remembering:

- **The fixture is GENERATED.** `tests/gen_context_compressor_flow3_cases.py` writes the jsonl, so an io script added by
  hand to the fixture is lost on the next regen and the case stops exercising the seam. Fix the generator, regenerate.
- **`cc3_s()` frees its argument** (`{ json_string(buf); free(buf); }`), so `ret = cc3_s(stub); free(stub);` is a DOUBLE
  FREE. The harness died with `rc=0xC0000374` and *zero output*; the bake driver reports that as "harness produced
  nothing", which reads like a build failure. Bisect by printing a marker to stderr per step -- stdout is buffered and
  lost on the crash.
- **`json_string_value(v)` does not check the node type** (`((v) ? (v)->str_val : NULL)`); use
  `json_string_value_safe()` for a value that may be a JSON null, or `strlen` walks a garbage pointer.

The harness-side gap: `_result_failure_suffix` was missing from the `_cc()` shim, which pinned a fixed
SimpleNamespace. `_cc()` returns the origin MODULE in the reference precisely so attributes are read at call time; the
shim must proxy the whole namespace, not a snapshot.


## F60 — an empty manager double fail-closed 13 cases (CLOSED, 13 -> 0 of 163)

`_tool_override_allowed` (hermes_cli/plugins_context.py:398) is

```
if self.manifest.source == "bundled": return True
try:
    from hermes_cli.config import load_config
    with _facade()._plugin_home_scope(self._manager.owner_home):
        cfg = load_config() or {}
except Exception:
    return False          # fail closed: better to break the override than silently grant it
return _facade().plugin_capability_granted(self.plugin_id, "tools.override", config=cfg)
```

The oracle's `_ManagerDouble` was `class _ManagerDouble: pass`, so `self._manager.owner_home` raised AttributeError, the
`except Exception` swallowed it, and the reference answered **False with a trace containing only `import_config`** -- for
every case where the port went on to enter the home scope, read the config and log the decision. Thirteen cases that
read as port defects and were, in fact, the harness failing closed on its own double.

Two harness lessons, both the same shape as F55/F56:

- **A fail-closed reference turns a missing attribute into a plausible answer.** The double must carry every attribute the
  guarded block touches, or the area grades the swallow, not the logic. `owner_home` is set from the fixture's
  `home_path` (the fixture spells the same value differently) in `build_manager`, so a per-case home reaches the
  reference instead of a default.
- **After fixing the double, re-bake before recording.** A `record --force` taken while bake still reports a mismatch
  bakes the port's answer as the golden and the sweep then says MATCH for the wrong reason (the F11 trap). Here the first
  record produced a `home=/h/s1` golden against the case's `home_path=/h/proj`; the alias fixed the reference and the
  second bake reported 0.


## F61 — two "moved module" oracles and one dropped projection field (CLOSED: w24 12->0 of 22, w23 11->0 of 37)

**`w23_manifest_27beb4`.** `agent/pet/manifest.py:107` imports `from utils.url_safety import create_ssrf_safe_client,
is_safe_url` -- the module moved out of `tools`. The oracle registered only `tools.url_safety`, so the REAL utils module
answered, its `create_ssrf_safe_client` ran a real `import httpx` and `httpx.Client(...)`, and the stub httpx (which only
carries the two names the stubbed path used) had no `Client`: every fetch case came back
"could not fetch petdex manifest: module 'httpx' has no attribute 'Client'". Same fault as F48/F55, third module move in
this sweep; the fix is to register the stub under the NEW path (and keep the old one aliased, so an older importer still
finds it).

**`w24_methodstoo_3c78d0`.** `_run_plugin_command` builds a five-key context
(`methods_tools_plugin_commands.py:30-32`) and the port projected four:
`"session_agent": session.get("agent") if session else None`. Without it a plugin slash-command that needs the live
agent's identity got none. The neighbouring `session_id` line uses **`getattr(session.get("agent"), "session_id", None)`**
-- getattr, not a mapping lookup -- so a session whose `agent` is a plain dict has no session_id attribute and the chat
key wins; the fixture has a case for exactly that (`dict-agent-falls-back`). I briefly "fixed" the port to read the dict
key and that case failed: **the fixture encodes getattr semantics on purpose**, and a JSON-object "agent" in the harness is
NOT an attribute holder here.


## F62 — Matrix: a seam named after nothing, and two approval gates the port never ran (CLOSED, 33 -> 0 across flow/flow3/flow7)

**`matrix_adapter_flow` (14).** `_resolve_matrix_bang_command` (adapter.py:145) imports **`is_command_on_input`**; the port
called a seam named `is_gateway_known_command`, a name that exists nowhere in the reference. The oracle stubbed the same
wrong name, so both sides skipped the known-command pass and a `!word` resolved (or not) purely from the skill table --
in one case answering `"help"` where the reference answers `None`. Fix on all three layers (C, oracle stub, 19 fixture
keys).

**`matrix_adapter_flow3` (5).** Two approval gates were missing and one stub was short a name:

- `answerable_request_ids` imports **`list_gateway_approval_authority`** in the same statement as
  `resolve_gateway_approval_card` (approval_actor.py:141). The `tools.approval` stub carried only the second name, so the
  ImportError path answered "not authoritative" and five reaction cases graded the swallow.
- `_handle_approval_reaction` refuses **silently** when `approval_is_list_only(...)`: "feedback can itself become another
  bot's input" (adapter.py:2412-2414). The port sent the visible refusal unconditionally -- in a peer-bot room that line
  re-enters the loop it exists to stop.
- `_validate_matrix_prompt_reactor` computes `list_only = prompt_label == "approval" and approval_is_list_only(...)` and
  **skips the requester check** when true, because independent approvers must react even though Matrix normally requires
  the prompt requester (adapter.py:2493-2498). The port always applied the requester check, so an approver's reaction was
  refused in exactly the rooms that need it.

**`matrix_adapter_flow7` (4).** `_get_matrix_recovery_key_output_target` creates the parent with
`mkdir_under_hermes_home(path.parent) if named_profile_home(path.parent) else path.parent.mkdir(...)` (adapter.py:530).
The port always took the plain-mkdir branch, so a recovery-key file could land in a directory the runtime cannot later
protect (the owned-mkdir helper is what keeps the file inside the container's user). Ported with a new case
(`owned_home_uses_mkdir_under_hermes_home`) that fails if the branch is ignored.


## F63 — `/backup snapshot restore` was the one form the TUI *allowed*, and a recorded-green that hid it (CLOSED, 11 -> 0 of 184)

`_is_snapshot_restore` (tui_gateway/methods_tools.py:868-871) is
`words = arg.lower().split(maxsplit=2); return len(words) > 1 and words[0] == "snapshot" and words[1] in {"restore","rewind"}`.
The port judged the **first** word against `{restore, rewind}` -- the pre-`snapshot` form of the command. So `/backup restore`
was refused in the TUI (the reference allows it) and **`/backup snapshot restore` was not refused**, though that is exactly
the form that rewrites config/state on disk under a live agent with cached settings (`_cmd_snapshot`). It also raised
`IndexError` on a blank arg, where the reference short-circuits on `len(words) > 1`, and named `'split'` in the
AttributeError where the reference calls `.lower()` first.

Two lessons, both paid for here:
- The fixture's eight `_is_snapshot_restore` cases had been **recorded from the buggy port** (`"restore" -> true`,
  `"   " -> IndexError`, `'int' has no attribute 'split'`) and contained **no** `snapshot restore` case at all: the area
  swept MATCH while the discriminating input was absent. A recorded expectation is only evidence when a case exercises the
  branch; the case list was rewritten from the reference (12 cases, including `"restore" -> false` and
  `"snapshot restore" -> true`).
- `_plugins_settings` passed `_tools_mod("tools.mcp_tool_discovery")` -- the seam's **return** marker -- where the
  reference passes the module path `_tools_mod("tools.mcp.discovery")` (methods_tools.py:1903). The port asked for a module
  nobody names.

## F64 — cron execution identity: the oracle could not build the wrapper it was testing (CLOSED, 11 -> 0 of 11)

`w9_executionid_8a3a66` graded a `P = {"__raise__": "ImportError"}` on every case: the `agent.delegation_context` stub
carried only `is_delegated_child_context`, while `enter_cron_execution` imports `enter_non_dispatcher_owned_context` (and
`exit_...`) in the same statement -- then, once those existed, `CronExecution`/`_BoundCronExecution` were unbound because
the oracle execs **only function nodes**, and `_current_bound` was missing from `PORTED`. The fixture also seeded the
ContextVar with the *unwrapped* execution, so `current_cron_execution()`'s `bound.execution` had nothing to read. All five
are harness gaps (the live module defines them); the port's own values matched the reference on every case once the
harness could build them. Stub rule restated: a module stub carries **every public name** its importers reach for.


## F65 — A cancelled admission settled into a session nobody had restored, and prompts opened no card (CLOSED, 11 -> 0 of 174)

`_settle_cancelled` starts with `restore_retired(self, ref.session_id)` -- "the committed cancel unpinned it before the loop
got here" (gateway/session_authority.py:900-901). The port's `sau_settle_cancelled` went straight to `sessions[sid]` and
`_publish_pending`: a retired conversation that is never restored publishes a pending list into a row no viewer owns, so
every waiter on that admission (native delivery, API/webhook, ACP, viewer stream) blocks on a completion that cannot be
delivered. Ported at the head of the function.

`register_approval` and `register_clarify` both end with
`control_opened(self, session_id, live.controls, data['request_id'])` / `entry.clarify_id` (session_authority.py:1119-1120,
1127-1128). The port registered the control and returned: the hook that announces the prompt to waiters and the UI was never
called, so a registered approval opened no card. The same line is also what makes a payload without `request_id` raise
`KeyError('request_id')` and a mapping `entry` raise `AttributeError('clarify_id')` -- the port silently no-opped both, so a
caller passing the wrong shape learned nothing. Both ported, with two new fixture cases (`register_approval_opens_control`,
`register_clarify_opens_control`) whose traces carry a `control_opened` entry: without them the gate is unexercised and the
area would sweep MATCH with the hook still missing. `entry_as_object` on the clarify case lets the live reference see a
dataclass-like entry (its `entry.clarify_id` is an attribute read, not a dict lookup).


## F66 — The first-time wizard offered a menu it never honoured, and read its own freed array (CLOSED, 14 -> 0 of 180)

`_run_setup_wizard_impl`'s first-time branch builds its menu at RUN TIME (hermes_cli/setup.py:739-751):

```
power  = setup_quick.first_run_power_rows(config, imported_from)          # a claimed trial, a detected subscription
labels = [label for _key, label in power] + [label for label, _ in _FIRST_TIME_MODES]
pick   = prompt_choice("How do you want to power Hermes?", labels, 0)
if pick < len(power): ... _run_first_time_quick_setup(config, home, is_existing, power[pick][0])
label, runner = _FIRST_TIME_MODES[pick - len(power)]
```

The port carried a **static three-mode menu** instead ("Quick Setup (Nous Portal)" was a mode of its own), called the
question "How would you like to set up Hermes?", never asked `first_run_power_rows`, and indexed `_FIRST_TIME_MODES` by the
raw pick. Every answer was therefore routed by position: with a power row offered, `pick=1` (the free tier) ran **Full
setup** -- the wizard the user explicitly did not choose -- and `pick=2` (Full setup) ran Full setup by luck. Ported
verbatim; three new cases pin the offsets (`pick_first_power_row`, `pick_full_setup`, `pick_blank_slate`).

The ported block then held a second, non-obvious defect: `json_set(pa, "choices", choices)` hands the array to the seam
call, and the step label was read back **out of that array** afterwards -- a use-after-free. The exe was
non-deterministic (two runs of the same fixture differed at byte 58502: the label came back as `""` or the real text), which
also made the bake report 0, 1 or 2 mismatches for identical inputs. Labels are now copied into a local array; the exe is
byte-identical across runs.

Harness notes: `setup_flow2` scripts live under `in.seams` (not `in.io`), a bare list in `seams` is a SEQUENCE of returns,
so a seam whose return really is a list needs `{"__script__": true, "ret": [...]}` (now supported on both sides), and
`proj_action` projects a power-row lambda to `first_time_quick:<key>`.


## F67 — A PM control line meant for another request was forwarded, not refused (CLOSED, 10 -> 0 of 17)

`_read_controls` (pm/worker.py:26-31). A line carrying `"operation"` starts the next request and sets `request_id`;
**every** line must otherwise match that id or the reader raises `ValueError("unexpected PM control request id")` and
stops. The port adopted the FIRST line's id as the request id and only rejected subsequent *different* ids, so a control
line addressed to another request was queued and acted on -- the worker would serve a cancel/pause meant for someone else.
Ported verbatim, including the Python edge `message["id"] != None` (a null id matches an unset request_id). Five new cases:
matching operation+data, mismatched id (refused), a cancel line (pause set, not queued), a null id, and two operations in a
row (the second re-arms the id).

## F68 — Five oracles were grading MOVE SHIMS, not the code (CLOSED: w19 7 -> 0 of 24; w11/w14/w15 re-grounded; w8 re-verified)

`scripts/move/generate_shims.py` leaves a `try: ... hermes_agent.compat.install()` file at the old path. An oracle that
does `spec_from_file_location(Q + "/tools/<old>.py")` executes that SHIM: `live` holds the shim's globals, so a seam patched
on it (`live.browser_section = lambda: section`) is read by nobody and every case silently grades the real default. Three
concrete outcomes in this tree:

- `w15_browserses_71b99f` (11 red): every `browser.command_timeout` case graded 30, the real config, no matter what
  `section` the fixture supplied. Patching `browser.session_cloud` (the owner of `browser_cfg`) cleared all 11; the port's
  values (45 for `"45"`, 5 for `"2"`) were right the whole time.
- `w19_browsersup_1c8a2d` (7 red): the shim's owning module imports `from browser.supervisor import ...`, so stubbing only
  `tools.browser_supervisor` made all 24 cases answer `No module named 'browser'` -- an oracle that cannot build its
  subject and reports a Python error the port never produces.
- `w11_mcptooldi_fd99f7` (10 red): `tools/mcp_tool_discovery.py` forwards to `tools/mcp/discovery.py`, and the `scope` stub
  was registered only under the legacy name, so `_resolve_server_key` (the identity the reference resolves every wanted
  server through) was the REAL resolver. 10 mismatches cleared by loading the owner and aliasing `tools.mcp.*`.

`w8_browsersess_acacf0` and `w14_mcpelicita_0beae8` were also shim-loaded; re-pointed at their owners, both stay 0
mismatches, which is now evidence rather than luck. `tests/check_no_shim_oracles.py` walks every oracle's absolute quarry
paths and fails when one points at a shim (exit 1, lists the oracle and the owning module): run it before trusting any
green from a newly added oracle.


## F69 — Catalog caching: every free route was reported as cache-write priced (CLOSED, 11 -> 0 of 231)

`catalog_cache_markers` ends with `rate = float(row["pricing"].get("cache_write") or 0); return math.isfinite(rate) and
rate > 0` -- "the catalog lists free / automatic caching as 0.0000000000" (agent/prompt_caching.py:272-276). The port
answered `not (value is null or "" or "0")`, a STRING test: a **numeric** 0 was reported as cache-write priced (so a free
route was told it has explicit caching), a negative rate likewise, `"nan"`/`"inf"` likewise, and an unparseable string
raised nothing where the reference returns False through its `except (TypeError, ValueError)`. Rewritten to compute the
float (bool/number/string, `x or 0`, strtod with a full-string check, `isfinite(rate) && rate > 0`), with six new cases
(-1, "nan", "inf", "abc", "0.0000000000", 0.5, True).

`math` itself was unbound in the oracle (a module-level import the node-exec pass never runs), which is why all eleven
cases graded `NameError` and looked like a port crash.

## F70 — Fuzzy match: the unescape helper was called with three arguments out of four (CLOSED, 10 -> 0 of 122)

`_maybe_unescape_new_string(new_string, content, matches, old_string)` (tools/fuzzy_match.py:669-670) needs the user's
`old_string`: the rule is "a region char old_string never mentioned ... leaves new_string's `C:\reports` verbatim", i.e. the
decision depends on which escapes the OLD string carried. The port passed three arguments (the oracle's stub did too, so the
TypeError surfaced on the reference side first); every strategy-chain case then compared a trace missing `old_string`.


## F71 — Webapp loopback requests were refused, and the port-in-use exit code was a constant (CLOSED: web_server_flow 9 -> 0 of 195, flow2 9 -> 0 of 110)

`host_header_middleware` calls `_is_accepted_host(host, bound, trusted, bool(getattr(app.state,
"loopback_companion", None)))` (web_server.py:392-394) and `start_server_runtime` sets
`app.state.loopback_companion = None` (1482-1483). Neither existed in the port:

- the middleware never passed the 4th argument, so a deployment whose listener also binds a loopback socket beside a
  specific address (the gateway's Webapp) rejected **every** loopback request with the DNS-rebinding 400;
- `start_server_runtime` never set the attribute at all, so even the reference's `getattr(..., None)` default was absent
  from the port's own state window.

`raise SystemExit(_report_port_in_use(host, port, headless=headless))` (1419, 1509, lifecycle:462) hands the seam's
**return** to SystemExit. Both ports hardcoded 75 and discarded the answer, so the exit status a supervisor reads never
came from the function that decides it (and `str(SystemExit(None))` is `"None"`, not `"75"`).

Harness gaps in the same areas: `_is_accepted_host` and `_report_port_in_use` stubs were missing their last parameter
(`loopback_companion`, `headless`), so the reference raised TypeError on the very paths under test; and `web_server_flow2`'s
lambda extraction anchored on **exact line numbers** (120/132/153/1294), which upstream had shifted -- the area could not
even bake (`FATAL missing lambda __lam_profile_gate`). Anchors are now hints: exact line, else nearest, else the next
unclaimed lambda in the parent.

## F72 — A profile served elsewhere was ticked here too: every cron job in it ran twice (CLOSED, same area)

`profile_gate = lambda name, home: not _gateway_owns_cron(name, home) and run_elsewhere_for_home(home) is None`
(web_server.py:120-121): "A profile a plugin runs elsewhere is never ticked here, even through the single-store fallback
below." The port asked only who owned cron, so a profile another process serves was also ticked by this one -- duplicate
executions of every job in it. Ported, with two cases (`run_elsewhere_for_home` null -> tick, and a dict -> skip).


## F73 — `deadline_clock` vs `time.monotonic`: a cooldown that expires while the machine sleeps (CLOSED, fallback_cooldown 9 -> 0 of 215, chat_completion_helpers 1 -> 0)

The rate-limit cooldown is stamped and compared with **`hermes_time.deadline_clock()`**
(agent/fallback_cooldown.py:103, chat_completion_helpers.py:2010, agent_runtime_helpers.py:976), a process-local expiry
clock that *includes suspend* on Linux/macOS/Windows (hermes_time.py:44-52). The port used `time.monotonic()`, which does
not advance while the machine sleeps: a laptop that slept through a 30-minute cooldown woke with the deadline
**unexpired-equivalent** on one side and **expired** on the other depending on which path wrote `_rate_limited_until`. The
seam is now `deadline_clock` on both sides (fixtures renamed, 13 keys).

Two harness faults surfaced with it:
- `_fallback_chain_exhausted` **moved** from agent/chat_completion_helpers.py to agent/fallback_cooldown.py; the oracle
  looked for it in one file and reported `missing target defs` for an area that exists one module over. Target defs and
  their module-global constants are now looked up in both, from the module that defines them.
- `_headed()` imports `from browser.session_cloud import is_headed_mode` (2258-2260); the oracle stubbed only the legacy
  `tools.browser_session_cloud`, so all six `_headed` cases answered `ModuleNotFoundError('browser')` (the F68 shim class).

`tests/watercup/record_expected.py --only X` is a **substring** match: recording `chat_completion_helpers_flow` also
recorded `_flow2` and `_flow3`, and a red sibling turned the run into `RECORDED_RED` while the area meant was green (the
reverse of the danger: it hides which area is red). `--exact` was added; use it.


## F75 — `/details` is not a command: the completion table answered the wrong prefix (CLOSED, 9 -> 0 of 19)

`_details_completions(text, command="/verbose details")` (tui_gateway/command_discovery.py:89; the one caller passes
`"/verbose details"` literally at :320). The port matched the bare `"/details"` and sliced `s + 8`, so:

- the real command `"/verbose details"` returned **None** -- no completions at all, the feature was invisible;
- `"/details"`, which the reference does not complete for, offered the entire mode/section table.

Prefix, length and slice now come from one `W18_DETAILS_CMD`/`_LEN` pair. The fixture's ten `details_*` cases were
*written against the wrong prefix* (`"/details"`), which is why the oracle reported them as `py=None c=[...]`: the
expectation and the port agreed with each other and disagreed with the reference. Inputs corrected to
`"/verbose details"` and the tables verified identical under the right prefix.

## F76 — The Discord voice-input cases could not even import their subject (CLOSED, 10 -> 0 of 107)

`_process_voice_input` imports `from speech.voice_mode_transcript import is_whisper_hallucination` and
`from speech.transcription.transcriber import transcribe_audio` (discord/adapter.py:3798-3805). The oracle stubbed the
legacy `tools.voice_mode_transcript` / `tools.transcription_tools` only -- which are the MOVE SHIMS for those packages --
so every voice case answered `ModuleNotFoundError('speech')` and the port's `RuntimeError` looked like a port bug. Same
class as F68/F73: a shim's globals are not the owner's.

## OPEN — `restore_primary_runtime` is two lines and returns true

`src/agent/agent_runtime_helpers.c:113-125` clears `fallback_model`, `fallback_providers` and `max_retries` and returns
`true`. The reference (agent/agent_runtime_helpers.py:942+) first refuses to restore while the primary is still inside
its rate-limit cooldown (`getattr(agent, "_rate_limited_until", 0) > hermes_time.deadline_clock()`, :976), then resolves
the primary pool entry and only then clears the fallback fields. The port clears them **unconditionally**, i.e. a
rate-limited primary is reinstated on the very next turn -- the opposite of what the cooldown is for. No oracle covers
this function (`tests/.parity_baseline.json` lists it, nothing measures it), so it stays unmeasured until a harness exists;
recorded here rather than counted as a gain.


## F77 — The quarry was 632 patches behind, so "parity" was parity with a stale reference (measured 2026-12-01)

`git fetch` + `git cherry HEAD origin/main` in the quarry: merge-base == HEAD, **632 upstream patches missing**, newest
upstream commit same-day. 389 tracked `.py` files differ, 79 of them NEW modules, and 20 of those new modules have no
oracle SRC at all -- the port had never seen them:

    agent/turn_tool_tally.py, cron/scheduler_turn_verdict.py, gateway/cron_fire.py, gateway/run_media_append.py,
    gateway/run_turn_context_overflow.py, gateway/run_compression_hold.py, gateway/run_resume_evidence.py,
    gateway/run_inbound_reaped.py, gateway/relay/adapter_auth.py, cron/scheduler_adoption.py, cron/fire_claim_loss.py,
    hermes_cli/model_retirement.py, hermes_cli/kanban_db_respawn_guard.py, hermes_cli/gateway_launcher_viability.py,
    hermes_cli/gateway_migrate_backends_browser.py, plugins/platforms/matrix/adapter_catch_up.py,
    plugins/platforms/matrix/adapter_sync.py, agent/context_compressor_handoff_drive.py,
    tui_gateway/methods_tools_processes.py, scripts/bundles/msix_autoupdate.py

`scripts/sync-upstream.sh --now` fast-forwarded the quarry; the seven areas closed in this session were re-baked against
the new reference and all still agree (`w18_commanddis_8a156e`, `w18_pluginstra_7bc196`, `discord_adapter_flow13`,
`web_server_flow`, `web_server_flow2`, `fallback_cooldown_flow`, `chat_completion_helpers_flow`).

**Rule learned: re-fetch the quarry before trusting any "moved/renamed function" surprise.** Several of this session's
"upstream moved X" findings were two months of drift, not a design decision -- `_finish_layout` -> `finish_profile_layout`
among them.

## F78 — Two of the twenty missing modules were the cron verdict's own evidence (PORTED, both areas green)

`scheduler_turn_verdict` (26 lines) decides whether a finished cron turn counts as FAILED:
`_cron_failure_marker_error` accepts only the exact standalone `[CRON_FAILURE]` first line (rstrip'd) and keeps the rest
as evidence; `refused_turn_error` fires only when `attempted > 0`, `refused == attempted` and the marker has not already
spoken. `turn_tool_tally` (60 lines) is what fills `tool_calls_attempted/refused`: an attempt is booked BEFORE the call
runs (a malformed call beside a refused one must not read as "every call refused"), and a refusal needs positive
evidence -- `state.blocked` or the terminal guards' own envelope (`output == ""`, `exit_code in (-1, 1)`, `error` present,
and `status in ("blocked", "pending_approval")` or `approval_pending is True`).

Both ported C11 (`src/cron/scheduler_turn_verdict.c`, `src/agent/turn_tool_tally.c`) with harnesses and 31 + 22 cases.
Measured: `scheduler_turn_verdict` 22/0, `turn_tool_tally` 31/0, recorded, sweep MATCH.

Harness lesson: the module mutates the agent **in place**, so a harness that echoes the parsed input shows the oracle a
tally already carrying this call's increment (8 spurious diffs, all off by exactly one attempt). Echo a `json_copy`
snapshot taken at parse time.


## F79 — Two more of the twenty missing modules: the overflow verdict and the retirement table (PORTED, 28 + 23 cases)

`gateway/run_turn_context_overflow.py` is the gateway's ONE "this failed turn is a context overflow" verdict, asked by
both transcript persistence and the failed-reply rewrite. Compression is deliberately kept OUT of turns it cannot fix --
a content-policy block, a rejected reasoning setting, a quota wall, an overloaded local server -- so a reason outside
`{context_overflow, payload_too_large, long_context_tier}` returns False even when the error text mentions a context
window; only the generic `{format_error, unknown}` reasons fall through to the phrase scan, and a bare `400` counts only
past 50 history messages. An output-cap rejection is NOT an overflow unless the same text says the prompt/input is too
long.

`hermes_cli/model_retirement.py` is the static retirement table for Codex ids the ChatGPT backend answers HTTP 400 for
(`gpt-5.5`, `gpt-5.3-codex-spark`, `gpt-5.4`, `gpt-5.4-mini`) plus the notice builder. The `-900k` picker suffix is
stripped AFTER the wire normalizer, and `find_retired_primary_model` prefers `model.default` over `model.model`.

Both ported C11 with harnesses (28 and 23 cases), recorded, sweep MATCH.


## F80 — The handoff predicates were shipped but ungated, and three of them were wrong (CLOSED, flow6 4 -> 0 of 119; new gate 28 cases)

`agent/context_compressor_handoff_drive.py` (#80622) had been ported INTO `context_compressor_pure.c` under PoP
annotations, with no oracle anywhere: nothing measured `_handoff_carries_live_user_content`,
`reference_handoff_would_drive_next_model_call` or `is_compaction_summary_message`. Three defects lived there:

1. **`_strip_context_summary_handoff_message` never returned NULL.** The reference says outright "Returns a copy for
   non-handoff rows, the unwrapped prior-tail content for merged handoffs, and **None for standalone ones**"
   (session_rules/turns.py:641-644). The port fell back to a copy for every case, so
   `_handoff_carries_live_user_content` -- `strip(...) is not None` -- was **vacuously true for every summary row**, and
   `reference_handoff_would_drive_next_model_call` could never return true. The watercup gate for the strip had already
   documented this as an excluded divergence ("fail-open vs fail-drop contract gap"); nothing acted on it.
2. **The merged-completed-assistant exemption was missing** from the drive scan: a merged handoff delivered as an
   assistant reply with `finish_reason == "stop"` and no `tool_calls` is the model's own answer, not a row still
   carrying the user's ask.
3. **`is_compaction_summary_message` had no paraphrased path** (#132934) and leaked a `json_string` per call. A handoff
   the model re-emits keeps the bracketed marker but paraphrases the boilerplate, so the byte-exact prefix match misses
   it: the new `cc_is_paraphrased_handoff_head` requires the marker, compaction vocabulary inside the 400-character
   opening window, AND a `## Historical Task Snapshot` / `## Active Task` section -- a reply that merely quotes the
   marker stays a normal turn.

Also fixed: the delimiter form now strips BOTH ends of the prior tail (`content.split(delim,1)[0].strip()`), and
`cc_is_compaction_summary_message` reads the content node instead of allocating a throwaway `json_string`.

## F81 — Compaction summaries never reached the native replay sidecars (CLOSED, same batch)

`_merge_summary_into_tail_row` ends with
`carry_summary_into_replay_sidecars(msg, prefix=prefix, suffix=suffix)` -- "The converters replay native sidecars
instead of content: carry the added text into them" (agent/context_compressor.py:4912-4913). The port stopped at the
metadata and instead called `drop_stale_api_content`, **which the reference does not call in this function at all**. So
every converter-driven provider (Anthropic/Bedrock native blocks) replayed a conversation WITHOUT the compaction text --
the model was handed a stripped history and told to continue. The oracle also could not run at all
(`NameError: carry_summary_into_replay_sidecars`, 4 cases comparing a raised oracle against a real C result).

Port corrected to the reference's prefix/suffix order, generator updated to script the new seam, and the oracle's stub
made read-only (an earlier version rewrote `msg["content"]`, which made the reference look like it duplicated the
prefix inside the message).


## F82 — `whtarget` was green against an invented platform table and a non-hermetic oracle (CLOSED, 22 cases)

`is_known_platform` (gateway/webhook_targets.py:16-29) resolves three sources in order: `BUILTIN_DELIVER_PLATFORMS`,
`any(f.platform == name for f in LEFT_CORE)` "a route saved while core shipped it stays loaded", and
`platform_registry.is_registered(name)` under `suppress(Exception)`. The port had:

1. **five names the reference does not ship** in its builtin table — `dingtalk`, `feishu`, `wecom`, `wecom_callback`,
   `weixin` (they live in the derived `LEFT_CORE` catalog, not the builtin set, which is exactly `telegram, discord,
   slack, signal, sms, whatsapp, matrix, mattermost, email, bluebubbles, qqbot`). Those five made the port answer True
   for names the reference rejects;
2. **no LEFT_CORE branch at all** — a route saved for a platform that left core read as "unknown platform" and its sends
   were refused, the one case the reference's comment says must keep working;
3. **no registry branch** — a platform served by a secondary profile's plugin was refused.

The oracle was non-hermetic on top of that: it imported the machine's real `LEFT_CORE` (derived from local config at
import, `hermes_cli/left_core_migration/rows.py:317`) and the real plugin registry, so its verdicts were a property of
this machine's plugin set, not of the function. Both are now seams (`whtarget_io_t`) scripted per fixture case, and the
empty-name case is pinned to the reference's real behaviour: several catalog rows carry `platform == ""`
(`probe: LEFT_CORE platforms -> ['homeassistant', '', '', ...]`), so `is_known_platform("")` is **True** in the reference.

**Baker trap this exposed:** adding a new exported symbol to a ported file is not enough — `.testbin/bake_all/_objcache/
<area>.json` remembers the area's stub list, so the NEXT bake emits `void *whtarget_is_dispatchable_target_ex(void)` and
the link dies with `multiple definition`. Delete `_objcache/<area>.json` (and `<area>_stubs.c`) whenever a symbol set
changes.


## F83 — Every MCP oracle stubbed a module path the quarry deleted, so 16 gates measured the real module (CLOSED, 16 areas)

Upstream moved the flat MCP helper modules into a package: `tools/mcp_tool_common.py` -> `tools/mcp/common.py`, and the
same for `schema`, `errors`, `scope`, `config`, `loop`, `client`, `registration`, `transport`, `handlers`, `health`,
`oauth` (`ls tools/mcp_tool_common.py` -> "No such file"; `tools/mcp/common.py` exists). The oracles still registered
their stubs under `tools.mcp_tool_*`, so every `from tools.mcp.common import _core` in the live module bound the REAL
module instead of the stub: `current_scope`, `_servers`, `_lazy_server_configs` and `_server_tool_scopes` were never
driven from the fixture (adopted-key visibility answered False, `_server_key` ignored `current_scope`), and the real
`_filter_suspicious_mcp_servers` ran inside a gate that had no filter port, dropping an entry the C kept.

All 16 oracles now alias the new package name to the same stub object, right after the old-name registration (placing
it before `sys.modules["tools.mcp_tool_x"] = m` raises `KeyError` at import). 16 areas re-baked and re-recorded:
169+19+174+148+28+25+25+14+18+9+17+17+50+18+20+26 cases, 0 mismatches.

**Class rule:** a stub keyed by module path is only valid while that path exists. After `sync-upstream.sh`, resolve every
`tools.*` stub name against the quarry before trusting any verdict from that area -- a moved module turns a stub into a
no-op and the gate silently measures the reference against itself.


## F84 — `_core_carried` is a SET, not a predicate; the port skipped whole platforms (CLOSED in C, area red at 45)

`_core_carried(feature, selection) -> set[str]` (hermes_cli/left_core_migration/migrate.py:77-92) answers *which* of the
feature's toolsets core resolved on: a name in `feature.toolsets` carries that one, a name in `replaces_toolsets` carries
all of them, `"hermes"` is the legacy composite, and any other `hermes-<platform>` carries all unless `<platform>` is in
`off_platforms`. The only caller uses the result by MEMBERSHIP:

    missing = [ts for ts in feature.toolsets if ts not in current and ts not in carried]

The port collapsed it to `bool` and the caller did `if (cmf_core_carried(...)) continue;` — skip the whole platform. So a
platform where core carried ONE of two toolsets recorded NONE of them in `known_plugin_toolsets`, and the profile read
the other as known-and-off. Now `cmf_core_carried_mask()` fills a per-toolset mask, the caller skips member toolsets, and
the harness emits the sorted list the reference returns.

## F85 — LEFT_CORE grew from 9 rows to 17; the port's table stopped at yuanbao (PARTIAL: 8 rows added)

Live `LEFT_CORE` (hermes_cli/left_core_migration/rows.py) now carries 17 rows in tuple order: homeassistant, spotify,
langfuse, **google-meet**, **teams-pipeline**, mcp-serve, camofox, singularity, agent-importers, github-copilot, yuanbao,
**dingtalk**, **wecom**, **wecom(wecom_callback)**, **weixin**, **qqbot**, **feishu**. The port had the original 9. The
missing rows carry `left_at = 55` for dingtalk/wecom/wecom_callback -- they drive the "left in this release" announcement
and the version gate -- and `feishu` is `own_platform_only` with a 35-entry `off_platforms`, so its toolset-scope
conversion never ran. All 8 rows are transcribed (labels, `unchanged` texts, toolsets `feishu_doc`/`feishu_drive`,
legacy `hermes-feishu`/`hermes-gateway`, `left_at`).

Also: upstream replaced the module-level `_YUANBAO_OFF_PLATFORMS` tuple with a per-row derivation
(`_derive_off_platforms`, rows.py:308-317). The oracle's byte-pin against the deleted constant is now a pin on the
yuanbao row's derived `off_platforms`, and the oracle applies the live derivation (it needs `_core_platforms_except`,
which is imported, so it is not AST-extractable) -- before that the extraction ran with empty per-row lists and the area
could not execute at all.

**State: `config_migration_flow` is RED at 45/192** (backend_for 11, install_one 10, record_core_use 7, bootstrap 5,
migrate_home 4, ensure_bootstrap_env 3, ...). Not recorded. The first `backend_for` diff shows the reference raising
`ConfigBackendUnavailable("HERMES_CONFIG_BACKEND='remote' is not a config backend this build provides (expected 'file' or
'remote')")` -- a message that names the requested backend as available -- against a C that resolves the backend, so the
oracle's backend registry stub and the fixture disagree before any port question is decided.


## F86 — `_backend_for` imported through `sys.modules`; the reference uses `importlib.import_module` (config_migration_flow 45 -> 30, still red)

`config_backend.py:383-386`: *"Not a sys.modules lookup: another thread's first config read may still be running the
backend's body, which defines get_backend; import_module waits for that import."* The port looked the backend module up in
`sys.modules` first and returned whatever it found, so a module mid-import read as available and a `get_backend` that
raises during import was never surfaced; the ImportError `exc.name` rule (re-raise when the backend exists but is broken,
``ConfigBackendUnavailable`` when the name is absent) only ran on the fallback path. The `sys_modules_get` branch is gone:
every `_backend_for` now goes through `import_module` and the reference's two-condition exc.name test.

## F87 — matrix catch-up: the whole feature is unported, and its absence was hiding behind an oracle that crashed

`plugins/platforms/matrix/adapter_catch_up.py` (238 lines) is new and has no C counterpart (`grep -rn "catch_up" src/`
finds only cron misses). Upstream wires it into the adapter at `adapter.py:84` (import), `:680` (`self._catch_up =
MatrixCatchUp(resolve_catch_up_window(config.extra))`), `:1139-1203` (initial sync, `start_connect`, `flush_backlog`) and
`:1882-1888` -- inside `_on_room_message`: `take_exemption(event_id)`, `count_skip(self._startup_ts - event_ts)`,
`flush_backlog()`. The port's `_on_room_message` has none of it, so **messages sent while the gateway was offline are
never replayed even with `catch_up_window_seconds` set**, and the startup-grace WARNING the operator relies on is never
logged.

`matrix_adapter_flow7` (5) and `matrix_adapter_flow6` (6) were reporting exactly this: the oracle raised
`AttributeError: 'MatrixAdapter' object has no attribute '_catch_up'` / `NameError: 'CatchUpRateLimited'` while the C
returned success. Both oracle/expectation pairs were **re-recorded red by a batch that trusted a stale bake summary line**;
the red expectations are deleted (they now report NEEDS_PYTHON, which is honest) and the areas are listed as red until the
catch-up module lands.

`matrix_adapter_flow` itself was a real oracle defect: `_is_permanent_matrix_auth_error` and `_MATRIX_PERMANENT_ERRCODES`
moved to `adapter_sync.py` (`adapter.py:85` re-imports them); the oracle now execs that sibling. 0 mismatches.


## F88 — oracles stubbed modules that upstream replaced with FORWARDING SHIMS, so the seams never landed

`tools/browser_session.py`, `tools/browser_session_cloud.py` and `tools/browser_launcher_holders.py` are generated
forwarders ("`tools.browser_session` moved to `browser.session`", `tools/browser_session.py:2`), so the live code imports
`browser.session` / `browser.session_cloud` / `browser.launcher_holders` and the stub registered on the old path was dead
code. Every seam call made through the new path ran for real and went untraced, which is why whole case families read as
"trace mismatch" with the value identical on both sides.

Measured after stubbing both paths (and seeding `build_browser_env`, `records_lock`, `other_live_holders`, `held_here`,
`successor`, `hand_over`, `same_namespace` on the new module): `browser_launcher_flow` 24 -> **0** of 134,
`browser_launcher_flow2` 60 -> **0** of 187, `browser_tools_flow` 140/0. All recorded and swept MATCH.

The same class for a DELETED module: `agent/gemini_native_adapter.py` moved into the provider plugin package
(`plugins/model-providers/google/native_adapter.py`, 49 defs) -- added to `tests/quarry_paths.RENAMES` and the oracle's
hardcoded SRC replaced with the resolver. `gemini_transport_flow`: **288 cases, 0 mismatches**, recorded, MATCH.

`left_core_migration_flow` could not run at all (`FATAL missing defs`): `hermes_cli/left_core_migration` is a package,
so the oracle now concatenates every submodule (filename order, `__init__` last), auto-seeds table-row probes it does not
define instead of enumerating them (each upstream row adds its own `*_in_use`), skips the `LEFT_CORE =
_derive_off_platforms(LEFT_CORE)` assignment until the live derivation is importable, and exposes `table.LEFT_CORE`
because every submodule reads the table that way. It now reports **248 cases, 30 mismatches** instead of a FATAL, and the
sweep says NEEDS_PYTHON rather than a green it did not earn.


## F89 — the left-core oracle read this machine's Hermes install, and its Path double could not raise OSError

`left_core_migration_flow` was FATAL (package split) and, once it ran, 97 mismatches. Three separate causes, all in the
oracle, each measured after the fix:

1. **Hygiene**: `_install_command` reads the bundled-plugins lock at a path taken from the running install
   (`.../cache/default-plugins.lock`), so the oracle's answer depended on the operator's machine. `path_read_text` now
   defaults to "no file" (a real `Path.read_text` raises `OSError`, which is what the reference catches at
   migrate.py:333-338); 97 -> 14.
2. **`PathDouble` had no `read_text`/`exists`/`write_text`/`parent`/`mkdir`**, so the reference's `try: ... except OSError`
   turned into an `AttributeError` escaping the handler -- a spawn of fake mismatches on the once-only notice paths.
3. **Package extraction**: the submodules read the table as `table.LEFT_CORE` (rows.py:3), so the oracle now seeds a
   `table` namespace, execs every package-level def (private helpers like `_block_on` were NameErrors), and auto-seeds the
   row probes it does not define instead of listing them (30 -> 14; the earlier hand-written list went stale on every
   upstream row).

**Residual 14**: `moved_command_hint` (5) where the reference emits a second `path_is_dir` for the feature branch
(hints.py:194 `_install_command` then `:195 plugin_present`) and the C emits one, and `_plugin_lists`/`_bundled_plugin_selected`
cases whose fixtures never scripted the filesystem probes. Both need the fixture regenerated from the live reference
(`bake_all_oracles.py --write`), not a default invented in the oracle -- forcing an unscripted probe to `False` took the
count 14 -> 16, which is how I know the fixtures, not the oracle, are the remaining gap.


## F90 — Matrix startup catch-up ported as a module (171 cases, 0 mismatches); the adapter it plugs into is not ported

`plugins/platforms/matrix/adapter_catch_up.py` now has a C11 counterpart: `src/plugins/platforms/matrix/adapter_catch_up.c`
(985 lines) over `include/hermes_matrix_catch_up.h`, covering `resolve_catch_up_window`, `load_since` (utf-8-sig BOM,
`user_id` match, the `type(saved_at) in (int, float)` rule), `_joined_since_checkpoint`, `select_catch_up_ids` (window and
saved_at bounds, own-join guard over timeline+state, per-room cap, 100 overall, the limited/overflow log lines,
`(ts, event_id)` descending order), `_rate_limited`, `_cursor_rejected` and the whole `MatrixCatchUp` state machine
(`start_connect`/`take_exemption`/`count_skip`/`report_initial_sync`/`flush_backlog`/`_log_skips` text+reset,
`prepare_store` with `active = bool(window and inbound)`).

**Gate: `matrix_catch_up` — 171 cases, 0 mismatches**, recorded and swept MATCH. The gate was proven non-vacuous by a
deliberate `86400 -> 86000` mutation (4 mismatches) before restoring.

Deliberately NOT ported, and marked as such in the source: `persistent_sync_store` (needs `mautrix`), `initial_sync` /
`_since_sync` (async + live client). `build/objects.mk` is untouched, so the object is not linked into the product yet.

**Why that matters and what is still missing**: `src/plugins/platforms/matrix/adapter.c` has no room-message path at all
(`grep -n "on_room_message" src/plugins/platforms/matrix/adapter.c` -> nothing), so there is nowhere to call
`take_exemption` / `count_skip` / `flush_backlog` the way `adapter.py:1882-1888` does. The feature is genuinely absent
from the product, not merely unwired: `matrix_adapter_flow6` (6) and `matrix_adapter_flow7` (5) stay RED and unrecorded
until that path exists. Recording them green now would be recording the oracle's own ImportError.

## F91 — `_is_demotable_text` short-circuit order (context_compressor_flow8: 1 -> 0 of 107)

`_is_demotable_text` (agent/context_compressor.py:770-776) is one `and` chain, so Python evaluates left to right:
`len(content) > min_prune_chars`, then the placeholder and prefix rejections, and only then `_is_summary_stub(content)`.
The port fired the `_is_summary_stub` seam BEFORE the length guard (`src/agent/context_compressor_flow8.c`), so a body
too short to prune still consulted the stub predicate -- and a caller that scripts no stub answered with a raise where
the reference returns False. Order restored to match the chain; no other fixture case moved. 107 cases, 0 mismatches,
recorded, swept MATCH.


## F92 — the update-dependency consent gate asked the wrong two questions (w18_pluginstra_7bc196: 11 -> 17 cases, 0 mismatches)

`_refresh_declared_dependencies` (hermes_cli/plugins_transaction.py:77-84) asks the membership question TWICE and keys the
refusal on the *unsatisfied* set:

```
after_needs  = needs_workspace_member(after)
if not after_needs: return
before_needs = needs_workspace_member(before)
added = tuple(s for s in unsatisfied_requirements(after) if s not in before.install_requirements)
if not added and before_needs: return
```

The port modelled it as one transition edge (`after_installs && !before_installs`) and walked `after_reqs` instead of
`unsatisfied_requirements(after)`. Three consequences, each now a fixture case: an update that adds specs to a declaration
which needs no workspace member still raised the consent wall; a declaration that lists requirements but sets
`installs_packages=False` was decided by the installs flag; and a spec already satisfied by the base environment was
reported as newly added.

`needs_workspace_member` is `assess_workspace_membership` (pm/plugin_declarations.py:899-921), whose first rule the port
can state exactly -- `external or (not installs and not requirements) -> False` -- and whose remaining rules depend on the
base environment, `[tool.uv.sources]` and build-system, i.e. on a boundary this pure function cannot see. So the oracle
scripts `unsatisfied_requirements(after)` as a seam (`unsatisfied_after`) and states only that first rule, and the fixture
now carries `before_external` / `after_external` / `unsatisfied_after`. **11 -> 17 cases, 0 mismatches**, recorded, swept
MATCH, and the gate proved live: dropping the `external` clause from the C gives **2 mismatches** on the new cases.


## F93 — the oracle watched the wrong module for the profile seeds (w23_profilesin_594c72: 9 -> 0 of 25)

`finish_profile_layout` seeds `.env`, `SOUL.md` and the no-bundled-skills marker through `_seed_file_if_missing`, which
is defined IN `hermes_cli/profiles_initialization.py:75` -- not imported from `hermes_cli.profiles`. The oracle replaced
`_seed_file_if_missing` on its fake `hermes_cli.profiles` module, so the live writer ran untouched: it really created the
files, recorded no action, and every seed action the C emitted (`seed_env`, `seed_soul`, `seed_marker`) read as a port
difference -- 9 of 25 cases.

The `profiles_initialization` module imports only `_PLACEHOLDER_ENV`, `NO_BUNDLED_SKILLS_MARKER`,
`_migrate_profile_config_if_outdated` and `write_profile_meta` from `hermes_cli.profiles` (at call time, :89-91), which
is exactly what the fake covers. Patch the live module's own global instead, and restore it in `finally`.
**9 -> 0 of 25**, recorded, swept MATCH. The C was right; the measurement was blind.


## F94 — `_classic_turn_holds` went async and its eviction moved out of the runner (session_authority_flow: 6 -> 0 of 174)

Two drifts in one function:

1. **The call site.** `_classic_turn_holds` is `async def` now (gateway/session_authority.py:1025) because it awaits the
   reaped-eviction hop. The oracle called it without awaiting and compared `"<coroutine object SessionAuthority...>"`
   against the C's bool on all 6 cases.
2. **The seam.** `evict_reaped_agent_off_loop` is imported from `gateway.run_inbound_reaped` at module scope
   (:22) and awaited at :1040 -- a worker-thread state.db read, i.e. a boundary. The port called
   `runner._hm_evict_reaped_agent`, a seam the reference never reaches, so the C's trace had an event the reference did
   not. Renamed to the real seam with the same `{"route": ...}` shape.

Because the oracle AST-extracts its defs, the module-scope import never runs, so the seam name has to be seeded into the
namespace (`NS_SA["evict_reaped_agent_off_loop"] = arec(...)`) rather than stubbed in `sys.modules` -- the same trap as
F93. The three-way seam registry caught the rename as "fixture io keys without a seam" until the fixture's io key was
renamed too. **174 cases, 0 mismatches**, recorded, swept MATCH.

## F95 — a stale triple is not a measurement: 9 carried "reds" were already green

The carried red list included `tui_dispatch_flow` (15), `cli_gaps_revive1` (14), `account_usage_nous_flow2` (14),
`w28_webserverd_919ecc_p1` (13), `main_cli_flow3` (25), `w9_executionid_8a3a66`, `matrix_adapter_flow3`,
`plugin_revive`, `session_authority_flow` and `context_compressor_flow3` (`rc=3221226356`, 0xC0000374 heap
corruption). Re-baked from the current sources with `.exe/.exe.key/_objcache` deleted, they measured:

```
tui_dispatch_flow            132 cases, 0 mismatches      cli_gaps_revive1        186, 0
account_usage_nous_flow2     144, 0                     w28_webserverd_919ecc_p1  82, 0
main_cli_flow3                79, 0                     w9_executionid_8a3a66     11, 0
matrix_adapter_flow3         127, 0                     plugin_revive            163, 0
context_compressor_flow3      98, 0  (rc=0, no longer crashes)
session_authority_flow       174, 0  after F94
```

Nine of the ten were recorded and swept MATCH. The heap-corruption exit code came from a binary that no longer exists;
I did not change a line to make it go away, so the honest statement is that the crash is not reproducible from the
current source -- not that it was fixed. This is the census's failure mode: a RED row whose expectation predates the
current build is a statement about an old binary, and re-baking is the only way to tell the two apart.


## F96 — `_compressor_max_tokens` stopped recognising providers by name (agent_init_flow: 5 -> 0 of 185)

`agent/agent_init.py:1769-1784` now asks the provider profile, not the provider string:

```python
with suppress(Exception):
    from providers import get_provider_profile
    profile = get_provider_profile(getattr(agent, "provider", "") or "")
    reserved = profile.implicit_max_output_tokens(
        model=getattr(agent, "model", None), base_url=str(getattr(agent, "base_url", "") or ""),
    ) if profile is not None else None
    if reserved is not None:
        return reserved
return GEMINI_DEFAULT_MAX_OUTPUT_TOKENS if is_native_gemini_base_url(agent.base_url) else None
```

The port hard-coded `provider in {"gemini","google","google-gemini","google-ai-studio"}` and only fell back to
`is_native_gemini_base_url` otherwise, so `provider="gemini"` on a non-gemini `base_url` returned 65,535 where the
reference returns `None`, and no provider that reserves tokens through its profile was modelled at all. Three separate
defects, all found only after the gate was unblocked:

1. **The name guess** — replaced by the profile branch, with `get_provider_profile` and
   `profile.implicit_max_output_tokens` as seams (`model`/`base_url` threaded, `None` base_url coerced to `""`).
2. **The exception boundary** — the last line of the reference is OUTSIDE the `with suppress(Exception)`, so a raise
   from `is_native_gemini_base_url` propagates; the port swallowed it into `null`, turning a raise into a value.
3. **The oracle's stub** — it stubbed `agent.gemini_native_adapter.is_native_gemini_base_url`, but the function-body
   import is `from agent.gemini_urls import is_native_gemini_base_url` and the constant comes from
   `agent.gemini_model_family`, so the *real* functions ran untraced and the C's recorded call looked like an extra
   event. A stub on the wrong module is invisible: it neither binds nor fails.

Six cases added for the profile branch (reservation returned, `None` reservation falls through, lookup raising, reserve
raising, explicit `max_tokens` short-circuit, argument threading). A `return reserved` mutation produces 2 mismatches;
restored, **185 cases, 0 mismatches**, recorded, swept MATCH.


## F97 — base_flow: 15 -> 0 of 416, and three of them were not port bugs

`base_flow` (gateway/platforms/base.py) carried 15 recorded mismatches that decomposed into four unrelated classes:

1. **`prepare_tts_text` (3).** The reference (:3000-3011) is now
   `try: from speech.synthesis.text_normalize import prepare_spoken_text; return prepare_spoken_text(text,
   max_chars=None) except Exception: <old regex path>`. Two defects: the oracle stubbed
   `tools.tts_text_normalize` -- a path the reference no longer imports, so the *real* normalizer ran untraced -- and
   the port returned `""` for a `None` normalizer result when the reference returns `None` verbatim (the signature had
   to become `json_t *`; a str-returning C port cannot represent the difference).
2. **`_flush_text_batch_now` (1).** With no pending batch the reference returns `asyncio.sleep(0)` (:2478) and the
   caller awaits it; the port returned nothing, deleting an observable await point.
3. **`_acquire_platform_lock` (3 inheriting PYERRs + 1).** The refusal text moved out of base.py into
   `gateway.status_scoped_locks.scoped_lock_conflict(existing, resource_desc)` (:2155), which also returns
   `own_home` -- the port rebuilt the sentence locally from `owner_label` and never set
   `_platform_lock_own_home_code`. `own_home=True` also flips the log from `error` to `warning` (:2156), which the
   port could not express at all.
4. **Oracle fake-stack (11 PYERRs, 3 classes).** `KeyError('TextDebounceState')` -- the dataclass exec failed inside a
   silent `except: pass`, so the name was simply unbound; `AttributeError: BasePlatformAdapter has no attribute
   'send_image'` -- `send_animation` awaits it (:2903); `ImportError: scoped_lock_conflict` -- the stub listed only
   `release_scoped_lock`. **A silent skip and a silent stub both read as "port differences".**

Two encoding rules learnt the hard way: the fixture generator (`tests/gen_base_flow_cases.py`) is the source of truth
for `tests/base_flow_fixture` cases (editing the .jsonl is pointless -- it is regenerated and the harness embeds it as
`tests/base_flow_cases.h`), and an oracle seam scripted as a LIST is a per-call SEQUENCE, so a 2-tuple must be
scripted as one object (`{"message": ..., "own_home": ...}`), never as `[msg, own_home]`.

Mutation: forcing `own_home=false` in the port yields 1 mismatch; restored, **416 cases, 0 mismatches**, recorded,
swept MATCH.


## F98 — the same moved-module trap twice more, and an evaluation ORDER defect that hid behind correct values

**`platforms_base_flow2` 7 -> 0 of 192.** `cache_audio_from_bytes` (base.py:689-694) imports
`from speech.audio_container import sniff_audio_ext`; both the oracle's import gate and the port's failure message
still named `tools.audio_container`. The oracle died with `ModuleNotFoundError: No module named 'speech'` before its
first seam on 7 cases; after renaming the gate the only residual was the port's own message string, which names the
module it models.

**`run_shutdown_flow2` 12 -> 0 of 185.** Three layers, each of which converted an error into a *value*:

1. The ported methods call back through the class name (`run_shutdown.py:228` `GatewayShutdownMixin._cron_fire_admissions()`,
   `:1411` `._restart_watcher_env()`, `:827`). Extracting each method as a free function left that name unbound, so the
   call raised `NameError` **inside a `try/except` or a `suppress(Exception)`** and the driver reported 0 jobs where the
   port had 2. Fix: build a real class object holding every extracted method (`CLASS_ONLY` adds the five class members the
   ported ones reach for).
2. `_drain_work_counts` wraps its probes in `with suppress(Exception)`, and `suppress` itself was missing from the
   extraction namespace -- every probe raised `NameError`, the counts collapsed to zeros, and the values still *looked*
   plausible.
3. With the namespace whole, the residual was real: `_drain_work_counts` computes `cron = self._active_cron_job_count()`
   as its **first statement** (:823) and only then the `(agents, cron, api, deferred, delegations)` tuple. The port
   returned the right numbers in the wrong seam order -- and would also have survived a cron exception it should have
   raised. Seam order is observable; it is part of the contract, not an implementation detail.

Generalises F96/F97: **a stub or an extraction on a path the reference no longer imports is silent in both directions**
(it neither binds nor fails) and a helper the extraction forgets turns a raise into a value the driver happily reports.


## F99 — main_cli_flow2 13 -> 0 of 165: two moved seams, one use-after-free, one silent KeyError

- **`_resolve_workspace_key` (7).** main.py:1121 now calls
  `bounded_git_probe(["git","rev-parse","--show-toplevel"], timeout=5, env=os.environ)` and then `os.path.abspath(top)`
  (falling back to `os.getcwd()`), inside `hermes_cli._subprocess_compat`. The port still built its own
  `subprocess.run` argv dict and did the strip/returncode handling the helper now owns. Same class as F96-F98: a moved
  module, and the oracle had no stub for `_subprocess_compat` so the real probe would have touched the live git tree.
- **`_warn_retired_xai_models` (6 -> 0 in two steps).** The whole rendering path (`find_retired_xai_refs`,
  `format_issue`, four `sys.stderr.write` calls) is gone from main.py:1368-1376 -- it is
  `warn_retired_models_at_startup(load_config())` inside `try/except Exception: pass`.
- **A use-after-free that looked like a crash in an unrelated case.** `mc2_call` takes ownership of the args object
  (the trace node holds it); freeing it after the call leaves a dangling pointer and the harness dies with an access
  violation **while serialising the case**, not at the call. `rc=3221225477` with zero output on a one-line fixture is
  the signature.
- **A silent `KeyError` inside a bare `except Exception`.** The oracle's seam projection indexed `k["config"]` for a
  call site that passes the value **positionally**; the KeyError was swallowed by the reference's own try/except, so the
  seam looked like it never fired (PY trace n=1, C n=2). Projection is `a[0]`.

165 cases, 0 mismatches, recorded, MATCH.


## F100 — a missing helper is not a mismatch, and a deleted def is not a defect

- **`credential_pool_model_cooldowns` (new area, 61/0).** `first_429_rotates`
  (agent/credential_pool_model_cooldowns.py:64) decides whether a 429 rotates immediately or only after the cooldown
  window; `_recover_rate_limit` (agent_runtime_helpers.py:546-547) gates on it
  (`if not has_retried_429 and not first_429_rotates(error_context, pool, current_entry, model)`). The port inlined a
  partial copy that ignored `model` and the subscription-window clause, and the oracle never threaded `model` into the
  call. Both halves are now real: the module is ported once and called, and the driver passes `model`.
- **`config_migration_flow` 25 -> 0 of 202.** Fake-stack drift, not port logic: each stub repair moved the count
  (30 -> 23 -> 25) before the shape of the reference's `default_config_version` path was reproduced.
- **`agent_runtime_helpers_flow2` 11 -> 0 of 270.** 7 cases were the cooldowns seam above; the other 5 were
  `_gemini_native_client`, whose **def the reference deleted** (68337f292c routed the Gemini client through
  ProviderProfile -- a grep of the quarry finds no occurrence). A case for a def that no longer exists can only ever
  report a mismatch, so the cases are gone, the C implementation is marked `QUARANTINED` in place (not deleted), and
  the oracle now *asserts* it has no cases rather than silently dispatching a missing name.


## F101 — matrix_catch_up ported (171/0); and what a green gate does NOT say

`plugins/platforms/matrix/adapter_catch_up.py` (238 lines) is now C11: `resolve_catch_up_window`, `load_since`
(utf-8-sig BOM, `user_id` match, `type(int,float)` saved_at, 2-tuple), `_joined_since_checkpoint`,
`select_catch_up_ids` (window/saved_at bounds, own-join guard over timeline+state, per-room cap, 100 overall,
`(ts,event_id)` desc), `_rate_limited`, `_cursor_rejected` and the `MatrixCatchUp` machine. 171 cases, 0 mismatches;
mutation `86400 -> 86000` produced 4 mismatches, so the gate is live.

Two things this does **not** claim, and both are recorded rather than glossed:
- `persistent_sync_store` (needs `mautrix.client.state_store`) and `initial_sync`/`_since_sync` (async + live client) are
  **not ported**; they sit behind the `persistent_sync_store` seam and a numbered TODO block.
- `build/objects.mk` was left alone, so nothing links the object into the product binary yet. Green ≠ shipped.


## F102 — slack_adapter_flow 8 -> 0 of 295: the command registry renamed, and the "prefix short-circuit"

`plugins/platforms/slack/adapter.py:410-422` rewrites a leading `!cmd` to `/cmd` only when
`hermes_cli.commands.is_command_on_input(cmd_name)` says the command exists, and it skips the lookup entirely when the
token contains `/`. The port called a seam named `is_gateway_known_command`; the oracle, the fixture generator and the
port header comment all repeated that dead name, so on the reference side the real `is_command_on_input` ran untraced
(the stub bound nothing) and every `!help` case disagreed in the direction "port rewrote, reference did not". Renaming
the seam end to end (`is_command_on_input`, `{"name": cmd}`) closed all 8 with no change to the rewrite logic itself.

The lesson is F96-F99's, again: **a stub on a name the reference no longer imports is worse than a missing stub** -- it
compiles, it looks thorough, and it guarantees the comparison runs against the wrong function. The renames so far:
`tools.tts_text_normalize` -> `speech.synthesis.text_normalize`, `tools.audio_container` -> `speech.audio_container`,
`hermes_cli._subprocess_compat.bounded_git_probe`, `hermes_cli.model_retirement.warn_retired_models_at_startup`,
`hermes_cli.commands.is_gateway_known_command` -> `is_command_on_input`.


## F103 — goals_flow 8 -> 0, and a dead oracle that had been reporting nothing at all

`count_active_delegations` (hermes_cli/goals.py:948-956) imports `agent.subagents.background._LIVE_STATES` and
`_session_records`; the oracle stubbed the old `tools.async_delegation` path. The import raised, the function's own
`except Exception: return 0` swallowed it, and all 8 cases answered 0 with an **empty trace** -- which is exactly what
a "the port invented these calls" bug looks like from the C side. Renaming the stub module closed all 8 with no port
change.

`tui_methods_goals_flow` was worse: its oracle died at import with `NameError: _SUBGOAL_HANDLERS` (goal_command.py:130
is the table `_CONTROL_FIRST_WORDS` at :143 is built from; the Assign list extracted the second without the first).
The area reported `ORACLE ... <no output>` and was still counted as an area. Fixed, it reads **198 cases, 0
mismatches** -- i.e. it was green all along and nobody could see it. **An oracle that fails to load is not a red area,
it is an unmeasured one, and the census cannot tell the difference.**


## F104 — 100 oracles that had never measured anything, and the audit that finds them

Added **`tests/oracle_load_audit.py`**: it feeds every `tests/oracle_*.py` empty stdin and classifies the result. It
exists because a fatally broken oracle does not look broken in the census -- it looks like an area (F103), and a green
count that includes fifty unmeasured areas is a fiction.

First run: **oracles=2514 LOADS_OK=2413 TIMEOUT=1 UNMEASURED=100.**

The classes are distinct and each needs a different fix:

| class | example | fix |
|---|---|---|
| stub spine too thin | `session_rules.turns` missing `_HANDOFF_MARKER_PREFIX`, `_content_text_for_contains`, `_display_metadata_str`, `index_tool_call_uids` | drive the REAL module when it imports cleanly (it does) |
| constant moved / node kind changed | `CONTEXT_PRESSURE_REASON_VALUES`, `PRESSURE_CRITICAL` | extract from the live node (watch `AnnAssign`) |
| def moved | `_seed_file_if_missing`, `_is_handoff_event`, `_refresh_lock_path` | `MOVED_SRC` map, as in F96 |
| reference left core | 15 `feishu_adapter_flow*`, most `cn_*`, several `w19`-`w29` plugin areas | quarantine per `tests/oracle_quarantine/MANIFEST.md`, never delete |
| environment guard | `w22_*`: `HARNESS-ENV not isolated: HOME='C:\\Users\\eman5' SLERMES_HOME=None` | the harness must refuse to run against the real home |

Two closed with the "drive the real module" fix and are the first areas in this repo to be measured again:
`w7_streamdeliv_9f8ea8` (19 cases, 0) and `w8_microcompac_666e99` (21 cases, 0). Both had been counted as areas while
measuring nothing.

**Rule going forward: a new oracle must load bare before it gets cases.** `oracle_load_audit.py` is the gate.


## F105 — auxiliary_client_flow3 8 -> 0: a swallowed ImportError is a best-effort guard doing its job

`check_cancelled` (agent/auxiliary_client.py:1286-1300) imports `is_interrupted` from `tools.context` inside a
`try` whose `except Exception: pass` is deliberate ("Interrupt state is best-effort UX; never a new failure mode"). The
oracle stubbed `tools.interrupt`, so the real import raised, the guard swallowed it, and the trace stopped one seam
early -- which reads exactly like the port calling something the reference does not. Stubbing the live import site
closed all 8 cases of `check_cancelled`/`on_event`/`start` with no port change.

This is the ninth instance of the same class (F96-F103, F105). The generalisation that finally needs to be mechanical:
**an oracle stub is only valid at the exact path the reference imports from, inside the function body.** A grep for the
name in the reference is not enough -- grep for the `import` statement.


## F106 — five red areas, four of them one stale stub path each, and the build rule that wasted an hour

`w5_sttlease_a1f613` (8 -> 0 of 12), `w32_audio_a418b2_p2` (8 -> 0 of 41): the reference moved the lease and
transcription entry points to `speech.*`; the oracles still registered `tools.tts_tool_lifecycle` and
`tools.transcription_tools`, so the route ran the REAL module (real warm-up answering `noop`, real lease set answering
1, real `_HAS_FASTER_WHISPER` answering False) while the C answered from the fixture's script. Sixteen "port defects",
zero of them in the port. Same fix twice: register the double at the path the reference imports from (audio.py:368,
lease.py:44) and keep the old alias only if something else reads it.

`w23_sidecarpat_472c0c` (8 -> 1) was a missing `hermes_constants.mkdir_under_hermes_home` in the stub
(hermes_constants.py:495); `w24_sendtarget_a3cd9e` (8 -> 0 of 27) was TWO FIELDS the C's table never grew --
`sends_while_disabled` (send_targets.py:47) and `media_via_adapter` (:62) -- so every emitted policy object was short
two keys. A stale constant table and a stale stub path look identical from the mismatch count.

**The rule that cost the most time:** editing `src/*.c` does NOT change a bake. The bake links the **prebuilt object**
from `make`, so `sidecar_paths.c` kept answering 5 files after the edit until `make src/plugins/platforms/photon/sidecar_paths.o`
rebuilt it. Deleting `.testbin/bake_all/<area>.exe*` and the `_objcache/<area>.json` is necessary and NOT sufficient.

`context_compressor_flow8` closed at 107/0 (the `min_prune_chars` guard now short-circuits before `_is_summary_stub`,
matching context_compressor.py:770-776) and `slack_adapter_flow` re-measured at 295/0.


## F107 — the census RED label is not a work queue, and one real keyword was dropped

Sweeping all 117 RED areas from `areas.exe --scan`: **MATCH 95, NEEDS_PYTHON 22, DIVERGE 0**. So the census's RED is
mostly an artefact (a stale oracle signature or a stale expectation key), and acting on it by eyeball would have sent
seventeen people after sixteen non-defects. `sweep` decides; the census only nominates candidates -- but see below, a
MATCH there was still not proof.

`config_backend_flow` is the warning: sweep said MATCH, bake said **6 mismatches**. Its recorded goldens had been written
from a red run (`RECORDED_RED`), so the sweep was matching a wrong baseline. **Only a bake (oracle vs live) can promote a
census RED to green.**

The six were one dropped keyword: `bootstrap_deployment(..., *, home_elsewhere: Optional[bool] = None)` (config_backend.py:330,
forwarded to `_bootstrap` at :338). The port ignored it, the oracle's `_bootstrap` stub did not accept it, so the
reference raised `TypeError` before the function under test ran. Fixed on all four layers -- C signature + projection,
harness call, oracle stub, and the oracle DRIVER (which passed `inp.get(...)` positionally and so modelled "absent" and
"explicit None" as the same call). Two fixture cases (`home_elsewhere: true/false`) now prove the C propagates it; they
were added in `tests/gen_config_backend_flow_cases.py`, never by hand. 264 cases, 0 mismatches.

`plugins_cmd_flow2` 5 -> 0: `_set_plugin_enabled` ends `return True` (plugins_cmd.py:675); the port returned nothing, so
five cases differed on `ret` alone with identical traces. **Known unported branch, listed not hidden:** the
`unless_disabled` early return (:668-669) that vetoes an unattended install when `plugins.disabled` names the plugin. No
fixture reaches it and only `plugins_cmd_install` passes the flag, so porting it needs a `plugin_aliases` seam plus a veto
case; the C carries that as a TODO with the reference line numbers.

`config_flow2` 3 -> 0: `_cmd_config_set` now writes through `set_config_value_live` (config.py:3420, an in-function
import), so the oracle's `ns["set_config_value"]` recorder was never reached and the REAL writer ran into an unscripted
`recording_raw_config_write`. Ninth-plus instance of F96/F105: the stub must sit at the path the body imports from.

`w10_ratelimit_e741d9` 5 cases removed: `agent/rate_limit_credits.py` no longer defines `_is_nous_agent` (its remaining
defs are `_response_headers`, `_pct`, `_adopt_credits_state`, ...). The C entry point is marked QUARANTINED, not deleted;
18 cases remain and match.

## F108 — an expectation older than its binary is not a verdict, and the sweep says so

Sweeping my 74-area red list returned `MATCH 2336 NEEDS_PYTHON 121 OTHER 1`. None of the 121 were mismatches: the guard
read *"binary changed since the expectation was recorded"* (or the oracle-side twin). Every accumulated fix in this
session -- each `make <file>.o` changing a linked object -- invalidated the recorded goldens for every area that links
that object, so the sweep stopped comparing instead of reporting red. That is the correct refusal, and it is the reason
a green count must always name the date it was taken.

The repair order is the same one the pipeline has always demanded, now with the cache rule attached:

1. delete `.testbin/bake_all/<area>.exe*` and `.testbin/bake_all/_objcache/<area>.json` (bake_all_oracles prints **no**
   `ORACLE <area>: N cases` line when the exe is already up to date -- the scripting trap that made a whole batch read as
   "silent bake" while the areas were fine);
2. bake, and read `ORACLE <area>: N cases, M mismatches` -- extract the numbers, never grep for "0 mismatches";
3. record `--exact --force` **only** when `M == 0`, then sweep.

`tests/reverify_stale2.sh <arealist> <out.tsv> [start] [end]` does exactly that and writes `GREEN | RED | ERROR` rows, so
the stale backlog converts to verdicts instead of staying a list of "unknown". A `RED` row is a real port defect with a
measured count; an `ERROR` row is a gate problem (missing def, unbuildable harness), which F103 says is unmeasured rather
than red.


## F109 — a `try/except Exception` in the reference hides a wrong-arity double

`gateway_agent.py:1204-1207` wraps the modal withdraw in `except Exception: logger.debug(...)`. The oracle's args_fn for
`modal_withdraw_callback` was `lambda method: {...}` while the reference calls
`modal_withdraw_callback(current[1], owner=current[2])`, so the double raised `TypeError`, the reference swallowed it,
and **every** case that should have shown a fired callback showed an empty trace. A swallowed exception is a spec
(docs/dev, F96): when the P side looks silently idle where the C side acts, check the call's arity before believing the
C is wrong. Same class in the same area: a fixture `_open_request` with two elements made `current[2]` raise inside that
same `try`, with the same silent result.

## F110 — dicts are iterable: `a, b = {...}` unpacks KEYS

`for k, v in d.items()` is not the only shape; `a, b = some_dict` yields its keys, so a one-key dict reports
`ValueError: not enough values to unpack (expected 2, got 1)` and *not* "cannot unpack non-iterable dict object". The C's
unpack helper said the latter. In this tree `json_len()` is **array-only** — objects carry `->c.count` and `->c.keys[]`
— so a "got 0" after that fix was the helper reading length from the wrong union member.

## F111 — `/goal`, not `/subgoal`: the user-visible command name is behaviour

`tui_gateway/methods_session_control.py:399-403` maps `subgoal.add -> "/goal add"`, `subgoal.remove -> "/goal remove"`,
`subgoal.clear -> "/goal remove all"`. The port had `/subgoal`, `/subgoal remove`, `/subgoal clear` — so every manager
error told the user to run a command the CLI does not define. An internal action key and its user-facing prefix are two
different strings; a constant case is the cheapest place to catch the drift.

## F112 — regenerate the gate when the reference moves a package

`format_process_notification` moved from `tools.process_registry_notifications` to the
`agent.completion_notices` **package** (`rendering` submodule, `gateway/run.py:2870`). The oracle went on stubbing the
old home, so all four cases died `ModuleNotFoundError: No module named 'agent.completion_notices'` before a single seam
ran: unmeasured, not red (F103). Other gates read a `SimpleNamespace` double that gained a required attribute
(`.host`) and a module double that gained a function (`os.urandom`) the same way — a package/symbol move upstream is a
gate edit, and the gate must be re-generated from the live import site, not patched from memory.


## F113 — a gated port that nothing calls is a library, and the ledger must say so

`plugins/platforms/matrix/adapter_catch_up.py` (238 lines) is ported to
`src/plugins/platforms/matrix/adapter_catch_up.c` and gated at 171 cases / 0 mismatches, but `grep -rn 'hmcu_' src/`
returns **one** file: itself. The live `MatrixAdapter` that drives it (`adapter.py:680, 1139-1144, 1177-1187, 1203, 1705,
1882-1888`) has no C counterpart — `src/plugins/platforms/matrix/adapter.c` is a table of pure `w27_adapter_*` helpers
keyed to individual methods, not a stateful adapter with a sync loop. So the object was, until now, outside the product
binary entirely: `build/objects.mk` listed `matrix/adapter_crypto.o` and nothing else for that directory.

Wired in (2026-12-01): `src/plugins/platforms/matrix/adapter_catch_up.o` added to `build/objects.mk` beside the other
matrix objects; `nm -g` on the object shows only libc/libjson undefined symbols, so the link is clean. That makes the
catch-up machine part of the shipped library — it does **not** make it run, because the loop that would call
`take_exemption` / `count_skip` / `flush_backlog` does not exist in C yet. State that distinction in any parity claim:
"gated" (oracle green) and "reached by the product" (a call site in `src/`) are two different verdicts, and the second
one is the one a release needs.

## F114 — a set operation is behaviour: `name in spellings`, not `name in owned`

`enabled_by = owned if name in spellings else owned | {name}` (web_server_dashboard.py:785). The port tested
membership against `owned` and so added a name that was already covered by a spelling: `_owned: ["p", "shared"]`
where the reference says `["p"]`. Same shape as F110 (`x, y = {...}` unpacks keys): the *container* a membership test
names is part of the answer, and a rewrite that "looks equivalent" is not.

## F115 — a scripted seam must raise what the reference catches, not return the default

`_dashboard_stamp` catches `OSError` off `path.stat()`; `path.stat()` never returns `None`. A fixture entry of `NULL`
for a missing file made the PY side raise `TypeError: cannot unpack non-iterable NoneType object`, which the scan's
own `except Exception` turned into a "Bad dashboard plugin manifest" warning and an empty result — the port looked
wrong while the fixture was. Script `raise_("OSError", "ENOENT")` for a missing file: the C maps it to a null stamp
element and the reference to `None`, and both agree.

## F116 — a set in the reference's answer must be normalised on the oracle side, not the port's

`_spellings`/`_owned` are `frozenset`s: `json.dumps` refuses them, so the *report* printed a `TypeError` traceback
instead of a diff, and an earlier `norm()` that only handled `set` left `frozenset` alone. The C emits them sorted
(the reference's own `norm()` sorts sets), so ordering is not part of the contract; the oracle's `jnorm` now sorts
`set`/`frozenset` both.

## F117 — an exception the reference RAISES must be the class the reference catches

`_connect_initial_sync` re-raises `CatchUpRateLimited` (adapter.py:1147-1148). The oracle built scripted raises with
`type(kind, (Exception,), {})` when the name was not a builtin, so `except CatchUpRateLimited` never matched and every
connect case measured the *generic* handler instead of the re-raise. Resolve the name from the module namespace first;
a look-alike class turns a specific contract into a generic one and the gate cannot tell the difference.

## F118 — a fixture that predates its generator hides a whole branch

`matrix_adapter_flow7`'s fixture carried `named_profile_home`/`mkdir_under_hermes_home` keys that the generator never
wrote. Regenerating from the generator dropped them and the oracle's own seam-vs-fixture check caught it — which is the
only reason the gap was visible: the check existed, the fixture had drifted, and nothing else compared the two. When a
fixture is derived, regenerate before editing it, and treat "fixture key set != registry" as a red gate, not noise.

## F119 — a field set in the wrong ORDER is indistinguishable from a missing field
`relay_protocol_flow` reported four `__init__` cases differing at `_dialed_without_credentials` (null vs false):
the port never set `ws_transport.py:466`. After adding it next to `_handshake_succeeded` the area still failed, and the
key-level diff came back **empty** — every key equal. The compare is order-sensitive, so a key inserted at the wrong
position is reported as "differs at <nothing>", which reads like a phantom.
Place the field where upstream sets it (`ws_transport.py:466`, last, after `_auth_retry_pending`) and the empty-diff
state disappears. Corollary for gate authors: when a key diff is empty but the value compare failed, the difference is
ORDER — sort both sides or say so, never print nothing.

## F120 — "measured once" is the weakest kind of comment
`api_server_openai_routes.c` carried a comment asserting the observable error body was a serialised STRING ("measured:
py a JSON string, c a JSON object"), so the port dumped the body through `json_dumps_default`. Re-measured against the
live reference: py's body is an OBJECT (`_multimodal_validation_error` returns the content dict). All 14 mismatches in
`w27_apiservero_1a4ac2_p3` were that one shape. A comment that records a past measurement without the command that
repeats it will outlive its truth; state the reference file:line instead.

## F121 — an in-function import can walk past the seam recorder
`_finalize_picker_rows` imports its two helpers inside the branch (`model_switch_providers.py:1343-1344`). Two ways to
get this wrong, both silent-ish:
  * if the reference package is importable, the import resolves to the REAL function and the recorder never fires --
    the C shows a seam call, py shows none, and the branch is decided by live code (this is what adding the quarry root
    to `sys.path` did: it converted a loud ImportError into a quiet semantic drift);
  * if the parent package is stubbed with `__path__=[]` but the submodule is not, the import raises ImportError at call
    time and the case is unmeasured, not red.
Stub every submodule an in-function import names AND keep the reference package unimportable. And give each recorder
name an ARGMAP entry: a missing entry raises KeyError inside the recorder, which serialises as
`{"__raise__": "KeyError"}` and reads exactly like a port defect.

## F122 — a mutation test that stays green may be measuring a stale OBJECT
Trying to prove the new `credential_pool_model_cooldowns` gate is live, `CPMC_LIVE_RETRY_WAIT_CAP_S` was changed
60.0 -> 59.0 and the area was re-baked. It came back **61 cases, 0 mismatches** -- i.e. "the gate is blind".
It was not: `src/agent/credential_pool_model_cooldowns.o` was still the 05:16 object because the header changed and
nothing made the object stale. The exe was relinked (fresh timestamp) around a stale `.o`, and the bake's object
cache had no entry to invalidate because I had deleted only the area's `_objcache` json, not the `.o` itself.

    rm -f src/agent/credential_pool_model_cooldowns.o && make src/...o   # then the mutation bites: 61 cases, 2 mismatches
    restore the constant, rebuild, re-bake                            # 61 cases, 0 mismatches

Two rules follow:
  * before concluding "the gate cannot see this", check the OBJECT's mtime, not the exe's. A relink of an unchanged
    object looks exactly like a rebuild.
  * a mutation test must force the object: delete the `.o`, or touch the `.c`. This tree does not track header
    dependencies for these sources, so editing an included header rebuilds nothing.

## F123 — PROTECTED_PREFIXES, and why a prefix list is a gate's immune system
The same area's first bake "measured" `return 0` on all 61 cases: the linker stub pass (for symbols the port cannot
resolve) stubbed `cpmc_first_429_rotates` and its four helpers -- the gate's own subject -- because the symbol index
was one build behind. Adding `"cpmc_"` to `PROTECTED_PREFIXES` (tests/bake_all_oracles.py) fixed it, the same way
`regex_`, `json_` and crypto prefixes are already protected. A stub pass that can stub the thing under test measures
the stubber, not the port.

## F124 — a green expectation outlives the reference that produced it
Every oracle was run with EMPTY stdin, and any that did not print its own `ORACLE <area>:` line was listed. Out of
~250 oracles, six were anomalous; two were the interesting ones:

    async_delegation_flow2   ModuleNotFoundError: No module named 'tools.async_delegation'
    discord_adapter_flow7    FATAL oracle_discord_adapter_flow7: missing free def _standalone_close_response

Both had a recorded expectation with `graded=green` and the native sweep reported `MATCH` for them. The sweep compares
the HARNESS's output to bytes recorded when the oracle last ran -- it never runs Python, so it cannot notice that the
Python side has since stopped working. An area can therefore grade MATCH for months while nothing is being compared.
That is the same failure as an assertion nobody executes, one layer up.

What each turned out to be:
  * async_delegation_flow2 -- MOVED. upstream `4ae91d1a13` ("the delegation runtime moves to agent/subagents/") renamed
    `tools/async_delegation.py` -> `agent/subagents/background.py` (R098). Resolved through `quarry_paths.quarry_src`
    and loaded by path; the area came back at **154 cases, 0 mismatches**.
  * discord_adapter_flow7 -- REPLACED, not moved. `676987453d` turned the close path into
    `_standalone_read_response_bytes_limited(resp, limit_bytes)` in `plugins/platforms/discord/standalone_rest.py`: a
    different signature and a bounded-read contract. Not a rename an oracle can follow, so its seven cases were
    removed and the area now measures **115 cases, 0 mismatches** instead of being unmeasurable at 122.
  * the other four: `hermes_state_keys` and `kanban_schemas` were false positives (their oracles answer "0 cases" to
    empty input by design -- both bake green at 40 and 8); `conversation_compression` and
    `conversation_compression_flow` were oracles with NO fixture at all, now quarantined with a manifest row.

Run the audit again after any upstream pull: `printf '' | python tests/oracle_<area>.py` must print an ORACLE line, and
the fastest way to see the whole fleet is the empty-stdin loop that produced this list.

F124 is now a gate rather than a story: `make check-oracle-health` runs `tests/oracle_health.py`, which feeds every
oracle EMPTY stdin and requires its `ORACLE` line. An oracle that cannot start while `.testbin/expected/<area>.expected`
says `graded=green` is reported as **FAKE_GREEN** and exits 1. The empty-stdin audit found the two real cases by
accident; the gate finds them by default, which is the difference between a lesson and a habit.

## F125 — a frozen stub attribute list silently retires an area
`types.ModuleType` has exactly the attributes you assign. Oracles use it to fake the collaborators a reference module
imports, and that works until upstream adds or renames one -- then `from <mod> import <new_name>` raises INSIDE the
reference, no case runs, and the area keeps grading MATCH from an old expectation. Four areas were in that state on
2026-12-01 (`settle_handoff_hold`, `async_owner_scope`, `_session_key_namespace`, `CONTEXT_PRESSURE_REASONS`).

`tests/oracle_stubkit.py` fixes the class, not the four instances: `PermissiveModule.__getattr__` answers an unknown
public name by (1) the explicitly-stubbed seam, then (2) the REAL attribute loaded from the quarry module of the same
name, then (3) noop. Step 2 is what keeps constants honest -- `CONTEXT_PRESSURE_REASONS` must be the real frozenset, not
a function that returns None -- and step 3 keeps an unimportant collaborator from being a hard error.

## F126 — "the harness is not isolated" was five dead areas and one fake port defect
Four `w22_*` oracles exited with `HARNESS-ENV not isolated: HOME=... SLERMES_HOME=None`: they asserted the runner had
isolated the home, and the bake never does, so they printed nothing while grading green.

Making them create their own temp home exposed the sharper bug: `w22_ffmpegutil_86b841` expands `$SLERMES_HOME` in
11 of its 21 cases, and with the oracle in one temp dir and the C harness in another the same case expanded to two
different paths. The 11 "port defects" were two processes disagreeing about home. The bake already had the answer --
`tests/bake_all_oracles.py:_isolated_env` runs harness and oracle under one temp dir -- opted into by a `# ISOLATED_ENV`
marker whose name I had deleted along with the guard. All five carry it explicitly now.

Lesson: when an oracle refuses to run, the refusal is a measurement, not an inconvenience. Bypassing it produced a
green area; honouring it produced a red area; honouring it at the RIGHT level produced the truth.

## F127 — sixteen of the reference's files are not code, and nineteen areas were measuring them

`tools/mcp_oauth.py`, `tools/url_safety.py`, `tools/browser_session.py` and 13 sibling modules in the quarry are
forwarding shims emitted by the quarry's own `scripts/move/generate_shims.py`: ~1.6 KB each, no defs, body is
``tools.mcp_oauth`` moved to ``tools.mcp.oauth``. The real modules live elsewhere and are 10-40x larger.

An oracle whose `SRC` resolved to one of those paths therefore parsed a shim. Two outcomes, both bad and both looking
like something else:

  * `missing defs: ['_refresh_lock_path']` -> reads as a port defect or a moved function, and sends you hunting for a
    rename that already happened (`mcp_oauth_flow`, `mcp_oauth_flow2`);
  * a 0-case pass on a non-empty fixture -> reads as green (`GUARD` in `oracle_health.py` is the only thing that
    catches it).

`tests/quarry_paths.py:quarry_src()` follows the shim to its destination, the same way it already follows a rename,
because that is the same question: where is this module NOW. It is one rule, and nineteen oracles got it at once.

Measured, before -> after (all re-recorded, all MATCH):

    mcp_oauth_flow           DEAD  -> 184 cases, 0      tool_executor_flow          -> 197 cases, 0
    mcp_oauth_flow2          DEAD  -> 165 cases, 0      cli_gaps_revive1            -> 186 cases, 0
    ws_revive2               red   -> 210 cases, 0      vision_analysis_flow        -> 178 cases, 0
    browser_tools_flow             -> 140 cases, 0      chat_completion_helpers_flow3 -> 75 cases, 0
    w14_mcpelicita_0beae8          ->  51 cases, 0      w8_browsersess_acacf0       ->  39 cases, 0
    w26_processreg_e923be          ->  33 cases, 0      w11_mcptooldi_fd99f7        ->  25 cases, 0
    w15_browserses_71b99f          ->  24 cases, 0      w19_browsersup_1c8a2d       ->  24 cases, 0
    w17_webserver_4c1444           ->  21 cases, 0      url_safety_helpers          ->  16 cases, 0
    w11_hostedtool_48c71a          ->  13 cases, 0      tool_result_storage_filename ->   8 cases, 0
    tools_tool_output_limits       ->   3 cases, 0

Rule: a path that resolves is not a path that has code in it. When an extraction finds nothing, check whether the file
is a shim before concluding anything about the port; `grep -c "generate_shims" <file>` is the whole test.

## F128 — "-1 means absent" is an answer, not a missing one

`tests/oracle_memory_status.py` read the harness's `epoch` field with `float(c["epoch"])`. The harness's contract, in
`tests/t_port_memory_status.c:29`, is that "no timestamp" is encoded `-1`. So on five cases the oracle called
`abs(-1 - None)` and raised `TypeError` -- and the area printed no verdict at all.

That single crash had two costs: `oracle_health.py` correctly called it unmeasurable (a crash and a dead reference are
indistinguishable from outside), and the truth -- that the port was RIGHT on all 44 cases -- was invisible for as long
as the crash stood.

Lesson: a sentinel in the harness protocol is a value with meaning. Normalise both sides to the sentinel (`absent -> -1`)
and compare; never let "the field is absent" and "the field is the absent sentinel" become a third behaviour called
`None` that crashes.

