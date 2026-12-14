<!-- PARITY:AUTO -->| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Display Commands

7 commands in the `Display` category of the live registry (`COMMANDS[]` in
`src/hermes_cli/partial_compress.c`). All are CLI-only. Handlers:
`src/hermes_cli/write_approval_commands.c` (`/redraw`, `/verbose`, `/skin`,
`/statusbar`, `/busy`, `/indicator`) and `src/hermes_cli/cli_cmd_display.c` (`/pet`).
`/footer` is a **Config**-category command — see [config.md](config.md).

## `/redraw`

Forces a repaint. The CLI handler emits ANSI clear-screen + cursor-home and prints a
confirmation; the ncurses TUI has its own redraw path (`Ctrl+L`).

```
/redraw
```

## `/verbose`

Cycles tool-progress verbosity through three levels: `off` → `normal` → `verbose`
(not a binary toggle).

```
/verbose
```

## `/skin`

Shows or changes the display skin/theme. `/skin list` lists built-in skins;
`/skin <name>` activates one.

```
/skin [list|<name>]
```

## `/statusbar`

Shows or hides the context/model status bar: `on`, `off`, `status`.

```
/statusbar [on|off|status]
```

## `/busy`

Controls what Enter does while the agent is working: `queue`, `steer`, `interrupt`,
`status`.

```
/busy [queue|steer|interrupt|status]
```

## `/indicator`

Picks the busy-indicator style. Verified options: `default`, `dots`, `bar`, `face`.
With no argument it prints the current style.

```
/indicator [default|dots|bar|face]
```

## `/pet`

Petdex mascot management: `info`, `gallery`, `select <slug>`, `remove <slug>`,
`disable`, `scale <n>` (plus `enable` and `hatch` forms accepted by the handler).
Full documentation: [Pet System](../pet/index.md).

```
/pet [info|gallery|select <slug>|remove <slug>|disable|scale <n>]
```
