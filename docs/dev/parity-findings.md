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
