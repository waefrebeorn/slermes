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

# Known reds: gates that fail for a reason we have named

A red gate is only noise when nobody knows why. Each entry here is a failing area, the reason, and what would clear it.
An area leaves this file when it goes green, not when we stop looking at it.

Rule: no area is made green by reverting correct C to match a stale reference. If the port is right and the measurement is
behind, the entry says so and the red stays.

| area | cases | why it is red | what clears it |
| --- | --- | --- | --- |
| `w5_recovery_15f063` | cleared | the C's embedded startup script was missing upstream's `('pydantic-core', ...), ('pydantic', ...)` checks. Regenerated the literal from the live `pm/recovery.py` expression; 16/0. | done |

## ws_revive1 -- CLOSED 2026-12-01

Was `151 cases, 5 mismatches` (then 8 after the class extraction surfaced the real gap). Closed at
`155 cases, 0 mismatches`, recorded and `MATCH`:

    ORACLE ws_revive1: 155 cases, 0 mismatches
    RECORDED=1
    MATCH   ws_revive1

The port gained upstream's name-ownership guard (`_PluginNameOwners.others` :667-681, `_own_spellings` :743-748,
`_dashboard_name_taken` :721-742), the `_spellings`/`_owned`/`_stamp` fields (:783-784) and `_dashboard_stamp`
(:710-718). Mutation proof: forcing `taken = 0` in the guard turns the area red (`1 mismatches`); restoring it, a
re-bake and a re-record return to `155 cases, 0 mismatches`.

## Cleared 2026-12-01

`account_usage_nous_flow2` left this file: 144/0, recorded, `MATCH`. Upstream's `CreditsView` still carries six fields
(`failure: Optional[BillingLookupFailure]`, `agent/account_usage_nous.py:394`); the oracle's materializer now passes
`failure=d.get("failure")` and the serializer emits it, so the port's sixth field stopped being "extra".

## Cleared 2026-12-01 (second pass)

- `tool_guardrails_flow3` 95/0. Eight cases were **unmeasured**, not red: `SelfDouble` lacked the
  `_successful_streak_sig/_result/_count` triple that upstream's `after_call` keeps and `observe_call` reads
  (`agent/tool_guardrails.py:342, 470-475, 560`), so every observation died with `AttributeError` and the C's
  notices were compared against an exception. The C already implemented the streak; only the gate was blind.
- `kanban_adapter_flow` 269/0. Ten cases were unmeasured for the same species of reason: the oracle's
  `subprocess` double exposed only `run`, so `stdin=subprocess.DEVNULL` (`hermes_cli/kanban_db.py:97`) raised
  `AttributeError` INSIDE `_git_out`, whose own `except Exception: return None` swallowed it — the reference
  "returned None without calling anything" and the C looked like it was inventing a git call. With `DEVNULL`
  restored, one real port gap remained: the C's recorded kwargs omitted `stdin`. Added; 10 -> 0.

## Cleared 2026-12-01 (third pass): the last three, each with its measurement

- `w27_apiservero_1a4ac2_p3` 48/0 (was 14). One shape, two functions: `_multimodal_validation_error` and
  `_error_response` pre-serialised the error body with `json_dumps_default` behind a comment claiming a past
  measurement said py emits a string. The live reference hands back the dict; emitting the object closed all 14.
  `w27_apiservero_1a4ac2_p1` 43/0 and `_p2` 43/0 re-baked to confirm nothing else used the string form.
- `relay_protocol_flow` 207/0 (was 4). `_dialed_without_credentials` (`gateway/relay/ws_transport.py:466`), a
  `False` the port never initialised. Two rounds: adding it near `_handshake_succeeded` changed nothing and produced an
  EMPTY key diff; upstream sets it last, after `_auth_retry_pending`, and the state compare is order-sensitive.
- `ms_providers_flow` 154/0 (was 4). `_finalize_picker_rows` imports `model_retirement` inside the branch
  (`hermes_cli/model_switch_providers.py:1343-1344`). The oracle stubbed `hermes_cli` with `__path__=[]` but not
  `hermes_cli.model_retirement`, so the first in-function import raised and the branch was never measured; adding the
  quarry root to `sys.path` "fixed" the ImportError by letting the REAL module load, which silenced the recorder
  instead. Stub the submodule, keep the reference package unimportable, give the recorder an ARGMAP entry (a missing
  one surfaces as `{"__raise__": "KeyError"}`, indistinguishable from a port defect), and add the short-circuited
  `model_retirement` seam to the C. 2 -> 0.

## Cleared 2026-12-01 (fourth pass): the three the drift queue still named

The queue was NOT empty when the previous batch was pushed -- it named three areas, and `tests/oracle_drift.py` says
`0 area(s)` now. Recording the correction here because a commit message that claims an empty queue is exactly the kind
of unverified assertion this file exists to catch.

- `w21_context_1bf504` 28/0 (was 2). Never a port defect. The harness and the oracle expanded `$SLERMES_HOME` from
  DIFFERENT environments, so the same case asked two different directory questions. `bake_all_oracles.py` now runs
  both sides under one fresh temp dir for areas that opt in (`# ISOLATED_ENV`), so the expansion is identical.
- `w22_basepostde_1b117c` 20/0 -- and it had never been measured at all. Its oracle refuses to run without isolation
  (`check_isolation`: HOME must equal SLERMES_HOME and be a real dir) and the bake never provided it, so every run
  exited 2. The same opt-in isolation turned an unmeasurable area into a green one.
- `w21_statuspubl_e796de` 25/0 -- unmeasurable for a different reason: upstream MOVED the module
  (`hermes_cli/web_routers/status_public.py` -> `gateway/status_report/public.py`) and renamed
  `_anonymous_platform_entry` -> `public_platform_entry`. The oracle read the stale path, found one of its four names
  and exited with "oracle setup failed, missing [...]" -- which the bake reported as `<no output>`, not as a failure of
  anything. The oracle now resolves across both paths, maps the rename, and pulls `public_exit_reason` in as the live
  dependency the surviving function calls. The C needed no change.

Three of these arrived as `<no output>` / `rc=2` rather than as mismatches. An area that cannot run is not an area that
passes, and the sweep cannot see the difference -- only a re-bake of the queue can.

## Unmeasurable by construction (not red, not green)

`agent_runtime_helpers_flow2` measures **270 cases, 0 mismatches**, recorded, `MATCH`. It used to carry five more,
all `_gemini_native_client`, and they were removed from the fixture and the generator together.

Why: the reference DELETED the function -- upstream `68337f292c` ("route Gemini client ... through ProviderProfile")
took `_gemini_native_client` out of `agent/agent_runtime_helpers.py`. A differential gate needs two implementations;
with no live def there is nothing on the Python side to differ from, so the oracle now raises if a case names it
(`oracle_agent_runtime_helpers_flow2.py:1000-1001`) and the generator says `# _gemini_native_client: NO CASES
(quarantined)`.

What stays behind, on purpose: the C port (`src/agent/agent_runtime_helpers_flow2.c:1869-1900`, `PoP: ... (removed
upstream)`) is intact and unreachable from any case. Deleting a ported function needs an explicit decision, and there
are two: repoint the call site at the ProviderProfile path that replaced it (then the area measures the new shape), or
delete it. Until one is taken, this is a named open item rather than a silent gap -- and the 270 measured cases are
what the sweep's `MATCH` actually covers.

The distinction matters: a removed case is not a passing case. `2461 MATCH` counts areas, and this area's `MATCH`
covers 270 of the 275 behaviours it once did.

## Areas whose reference went away: what they measure now

| area | measured now | used to be | what happened |
| --- | --- | --- | --- |
| `agent_runtime_helpers_flow2` | 270 / 0 | 275 | `_gemini_native_client` deleted upstream (`68337f292c`) |
| `discord_adapter_flow7` | 115 / 0 | 122 | `_standalone_close_response` replaced by `_standalone_read_response_bytes_limited(resp, limit_bytes)` (`676987453d`) |
| `async_delegation_flow2` | 154 / 0 | — | module moved to `agent/subagents/background.py`; restored, nothing lost |

The first two are reductions, and the reductions are the point: seven cases that named a function upstream no longer has
were measuring an oracle that could not start. Their C ports stay in place (`docstring`'d as removed upstream) until a
decision is taken -- repoint at the replacement, or delete.

## v1.0.0 re-baseline bake (2026-12-10): 1911 clean / 564 oracle-fail / 53 build-fail

Quarry moved `8fe94adb87` (v0.23.5 canary +100) -> tag `v1.0.0` (`2e0157dd93`), then
`bake_all_oracles.py --write` over the full 2548-area set: `baked=2495 oracle_ok=1911
oracle_fail=564 build_failed=53`. Only the 1911 oracle-green areas are recorded
(`record_expected` writes green-only by construction); everything below stays red and
unrecorded until its row clears. Full per-area list: bake log failure section is capped
at 40 (`failures[:40]` in the baker) — regenerate the complete red list from
`areas.exe --scan` before quoting it.

Systemic classes named by the bake (each is one fix, many areas):

| class | witnesses | what clears it |
| --- | --- | --- |
| duplicate symbol `config_py_env_var_policy_name` (link) | `approvals_parse_indices`, `approvals_suggest`, `auth_url`, `banner_pure`, `banner_update` | dedupe the definition across `src/hermes_cli/config.c` siblings; relink |
| oracle missing-defs FATAL (upstream moved/renamed) | `auth_flow` (`_resolved_key`), `chat_completions_flow2` (`_is_openai_api_base_url`), `agent_runtime_helpers_flow`, `base_flow` (`_append_text`), `ccd` | repoint oracle extraction via `quarry_paths` MOVES + sibling sweep |
| oracle NameError extraction gaps | `agent_runtime_helpers_flow2` (`ROUTE_LEARNED_LEVEL_FIELDS`), `anon_auth`/`browser_connect` (`os`) | close over module globals in the exec namespace |
| oracle FileNotFoundError (unmapped moved file) | `appdetect`, `apppipe`, `appquote` | add RENAMES rows from the removal commits |
| genuine port drift vs v1.0.0 (mismatch counts) | `account_usage_flow2` 14, `api_server_runs_flow2` 13, `bedrock_transport_flow2` 13, `browser_launcher_flow2` 15, `browser_launcher` 9, `acp_gateway_server_flow` 9, `anthropic_adapter_flow2` 7, `auxiliary_client_flow` 5 / `flow2` 8, `backup_flow2` 6 / `flow3` 8, `agent_init_flow` 2, `agent_loop_revive` 3, `acp_tools_flow2` 2, `bedrock_adapter_flow` 1 | tier-4 port work per area (`mismatch_report.py` first) |
| harness crash rc=3221225781 (0xC0000409 stack overrun) | `account_usage`, `billing_usage` | port defect: find the crashing case, fix the port |

`browser_launcher_flow` also fails to link (`browser_launcher_flow.c: No such file or
directory` from its traced include) — a tree defect independent of the pull.

Outcome (same day): record pass `RECORDED=1908 RECORDED_RED=563 HARNESS_FAILED=24
NO_BINARY=30 UNMEASURABLE=23` (red rows write no `.expected`), then the native sweep:
`MATCH=2471 DIVERGE=0 NEEDS_PYTHON=1` (`cron_notepad`, volatile clock/path output — the
standing deferral). The duplicate-symbol row above is cleared by `e95d650ff` (config.c
alloc twin renamed; its gate MATCHes). The remaining reds are the oracle-repoint and
port-drift classes, worked area by area; none is recorded green.


