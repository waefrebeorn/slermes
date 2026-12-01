# Known reds: gates that fail for a reason we have named

A red gate is only noise when nobody knows why. Each entry here is a failing area, the reason, and what would clear it.
An area leaves this file when it goes green, not when we stop looking at it.

Rule: no area is made green by reverting correct C to match a stale reference. If the port is right and the measurement is
behind, the entry says so and the red stays.

| area | cases | why it is red | what clears it |
| --- | --- | --- | --- |
| `account_usage_nous_flow2` | 14 of 144 | `CreditsView` upstream has six fields (`failure: Optional[BillingLookupFailure]`); the port now emits all six, but the oracle's materializer and result serializer only produce five, so the port is "wrong" for matching upstream. `mat_cv()` was updated to accept the field; the serialization path still drops it. | teach the oracle's serializer to emit dataclass fields generically, or retire the oracle |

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
