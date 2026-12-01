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

## ws_revive1 -- 151 cases, 5 mismatches (2026-12-01)

`ws_u_discover_dashboard_plugins` only. Measured with
`python tests/bake_all_oracles.py --only ws_revive1` -> `ORACLE ws_revive1: 151 cases, 5 mismatches`.

The C port models the OLD `_discover_dashboard_plugins`. `hermes_cli/web_server_dashboard.py:757-792` now builds a
`_PluginNameOwners([(root, source) ... if source != "project"])` (:766), computes `spellings = frozenset(
plugin_spellings(child, child.name))` and `owned = _own_spellings(...)`, refuses a name through
`_dashboard_name_taken(name, child, source, spellings, owned, owners)` (:777-778), and emits three extra fields per
plugin -- `_spellings`, `_owned` and `_stamp: _dashboard_stamp(child)`. The C has none of that: no owners guard, no
spelling set, no `_stamp`.

It is a security-shaped gap, not cosmetics: the guard is what stops a project plugin from claiming a name a user or
bundled plugin already answers to (`_PluginNameOwners.others`, :667-681 -- "a project plugin may be refused a name but
never takes one from a user or bundled one").

Clearing it needs, in one change: the owners predicate (`others()` over `_installed_plugin_dirs` + `plugin_spellings`
+ `_portable_plugin_name`), the three result fields, and a gate that can drive them -- the oracle needs `stat` on its
`PathDouble` (it currently dies `'PathDouble' object has no attribute 'stat'`), plus stubs for `pm.plugins_state.
plugin_spellings` and `hermes_cli.agent_plugins.read_agent_plugin_manifest`.
