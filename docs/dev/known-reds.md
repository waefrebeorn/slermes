# Known reds: gates that fail for a reason we have named

A red gate is only noise when nobody knows why. Each entry here is a failing area, the reason, and what would clear it.
An area leaves this file when it goes green, not when we stop looking at it.

Rule: no area is made green by reverting correct C to match a stale reference. If the port is right and the measurement is
behind, the entry says so and the red stays.

| area | cases | why it is red | what clears it |
| --- | --- | --- | --- |
| `account_usage_nous_flow2` | 14 of 144 | `CreditsView` upstream has six fields (`failure: Optional[BillingLookupFailure]`); the port now emits all six, but the oracle's materializer and result serializer only produce five, so the port is "wrong" for matching upstream. `mat_cv()` was updated to accept the field; the serialization path still drops it. | teach the oracle's serializer to emit dataclass fields generically, or retire the oracle |
| `w27_apiservero_1a4ac2_p3` | 14 of 48 | exposed 2026-12-01 by `tests/oracle_drift.py` + a re-bake: the recorded answer was older than the quarry file the oracle reads, so the sweep said MATCH against a stale expectation. Buckets not yet read. | bucket the 14 and port |
| `kanban_adapter_flow` | 10 of 269 | same exposure (stale expectation re-baked). | bucket the 10 |
| `tool_guardrails_flow3` | 8 of 95 | same exposure. | bucket the 8 |
| `ms_providers_flow` | 4 of 154 | same exposure. | bucket the 4 |
| `relay_protocol_flow` | 4 of 207 | same exposure. | bucket the 4 |
| `w21_context_1bf504` | 2 of 28 | gate defect, not a port defect: both failing cases carry a `$SLERMES_HOME` path; the bake runs the harness with `SLERMES_HOME` set to the isolated dir while the oracle process inherits it unset, so `expand()` produces `/prof` -> `C:\prof` in py and the isolated path in C. The two processes are comparing different directories. | run the oracle in the same env as the harness (or stop deriving case paths from ambient env) |
| `w5_recovery_15f063` | cleared | the C's embedded startup script was missing upstream's `('pydantic-core', ...), ('pydantic', ...)` checks. Regenerated the literal from the live `pm/recovery.py` expression; 16/0. | done |

## Detail for the first entry

Upstream (`agent/account_usage_nous.py:389-395`):

    logged_in: bool
    balance_lines: tuple[str, ...] = ()
    identity_line: Optional[str] = None
    topup_url: Optional[str] = None
    depleted: bool = False
    failure: Optional[BillingLookupFailure] = None

Port (`src/agent/account_usage_nous_flow2.c`): `aun2_cv_carrier` emits all six, with `failure` null unless a classified
failure is passed (the `classify_billing_lookup_failure` seam is still unported -- see F5).

Observed diff, harness vs fresh `.expected`:

    WANT (reference)  {... "depleted": false}
    GOT  (our C)      {... "depleted": false, "failure": null}

The reference is missing the field, not the port.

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
