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

# MCP Commands

2 commands in the `MCP` category of the live registry (`COMMANDS[]` in
`src/hermes_cli/partial_compress.c`). Both handlers live in
`src/hermes_cli/cli_cmd_mcp.c`.

## `/mcp`

MCP (Model Context Protocol) server management. Registry subcommands: `status`, `list`,
`test <name>`. The handler additionally accepts `add`, `remove` (alias `rm`), and
`reload` forms. With no argument it behaves like `status`/`list` and shows servers and
their tools.

```
/mcp [status|list|test <name>]
```

**Examples:**
```
/mcp status
/mcp list
/mcp test filesystem
```

## `/reload-mcp`

**Print-only in the current build.** The handler reports how many MCP servers are loaded
and instructs you to edit `mcp_servers` in `~/.slermes/config.yaml` and restart — it does
not hot-reload configuration. Older docs claimed "applies changes without restarting";
that is not what the code does.

```
/reload-mcp
```
