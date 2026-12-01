# Known reds: gates that fail for a reason we have named

A red gate is only noise when nobody knows why. Each entry here is a failing area, the reason, and what would clear it.
An area leaves this file when it goes green, not when we stop looking at it.

Rule: no area is made green by reverting correct C to match a stale reference. If the port is right and the measurement is
behind, the entry says so and the red stays.

| area | cases | why it is red | what clears it |
| --- | --- | --- | --- |
| `w21_context_1bf504` | 2 of 28 | gate defect, not a port defect: both failing cases carry a `$SLERMES_HOME` path; the bake runs the harness with `SLERMES_HOME` set to the isolated dir while the oracle process inherits it unset, so `expand()` produces `/prof` -> `C:\prof` in py and the isolated path in C. The two processes are comparing different directories. | run the oracle in the same env as the harness (or stop deriving case paths from ambient env) |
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
