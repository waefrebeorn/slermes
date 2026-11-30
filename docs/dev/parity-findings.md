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

**Still open: the three `int` fields.** They are not modelled in C. `int | None` needs a sentinel or a paired
`has_*` bool in a C struct; that is a design decision, not a mechanical edit, so the gate compares the BOOL SLICE only and
says so in its own header. Do not read the green gate as covering the counters.

## Why the gates could not see either one

`src/agent/turn_retry_state.c` had no harness. Its API is 23 near-identical accessors -- exactly the shape where a
copy-paste index bug hides, and exactly the shape a compiler cannot check. `tests/t_port_turn_retry_state.c` now calls
every setter through a function-pointer table and snapshots all 23 flags after each one, so a setter or getter wired to the
wrong `IDX_` slot fails immediately. `src/hermes_cli/commands.c` still has no harness (F1) -- it is a hub with 96 handler
symbols and a large extern surface, so it needs an object-linked area rather than a single TU.
