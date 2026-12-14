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

# Security Commands

5 commands in the `Security` category of the live registry (`COMMANDS[]` in
`src/hermes_cli/partial_compress.c`). Handlers: `src/cli/cli_cmd_security.c`
(`/secrets`, `/auth`, `/key`) and `src/hermes_cli/write_approval_commands.c`
(`/approve`, `/deny`).

## `/approve`

Approves a pending dangerous command. Gateway-only (skipped by CLI dispatch). The
handler also supports `list` (show the approval cache) and `clear` (clear cached
approvals).

```
/approve [list|clear]
```

## `/deny`

Denies pending dangerous commands: resets the session approval state and clears the
approval cache. Gateway-only.

```
/deny
```

## `/secrets`

Manage secrets: `list`, `get`, `sync`, `status`.

```
/secrets [list|get|sync|status]
```

## `/auth`

Provider authentication status. Registry subcommands: `status`, `providers`. The handler
also implements `login`, `refresh`, `tokens`, and `validate` forms (provider-specific
flows live in the `port_auth_*` modules). There is no `logout` subcommand in this C
handler.

```
/auth [status|providers|login|refresh|tokens|validate]
```

## `/key`

Manage API keys: `list`, `set <provider>`, `show <provider>`, `unset <provider>`.

```
/key [list|set <provider>|show <provider>|unset <provider>]
```

**Examples:**
```
/key list
/key set openai
/key show openai
/key unset openai
```
