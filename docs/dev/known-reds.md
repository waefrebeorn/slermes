# Known reds: gates that fail for a reason we have named

A red gate is only noise when nobody knows why. Each entry here is a failing area, the reason, and what would clear it.
An area leaves this file when it goes green, not when we stop looking at it.

Rule: no area is made green by reverting correct C to match a stale reference. If the port is right and the measurement is
behind, the entry says so and the red stays.

| area | cases | why it is red | what clears it |
| --- | --- | --- | --- |
| `w27_apiservero_1a4ac2_p3` | 14 of 48 | exposed 2026-12-01 by `tests/oracle_drift.py` + a re-bake: the recorded answer was older than the quarry file the oracle reads, so the sweep said MATCH against a stale expectation. Buckets not yet read. | bucket the 14 and port |
| `ms_providers_flow` | 4 of 154 | all four are `_finalize_picker_rows` with a model missing from the row. The C calls the `model_requires_account_discovery` seam; the reference resolves it through an in-function `from hermes_cli.models import _model_requires_account_discovery` (`model_switch_providers.py:1343-1349`) which reaches the module the oracle DOES stub, yet the PY trace stays empty -- the call is not reaching the recorder, so the branch is decided by the real function and the row is left alone. Making in-function imports use the seam is a gate fix, not a port fix. | route the in-function import through the recorder (or exec the function with its globals rebound) |
| `relay_protocol_flow` | 4 of 207 | same exposure. | bucket the 4 |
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
