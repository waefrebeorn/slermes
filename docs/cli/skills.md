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

# Skills Commands

5 commands in the `Skills` category of the live registry (`COMMANDS[]` in
`src/hermes_cli/partial_compress.c`). All handlers live in
`src/hermes_cli/cli_cmd_skills.c`.

## `/skills-hub` (`/hub`)

Skills hub catalog: `list`, `search <query>`, `show <slug>`, `sync` (refresh catalog
from network). The handler fetches the catalog and prints matching skill metadata.
(The same file also contains the wider hub router `hermes_cli_skills_hub_skills_command`
with install/inspect/audit/etc. actions; the slash handler exposes the four subcommands
above.)

```
/skills-hub [list|search <query>|show <slug>|sync]
```

**Examples:**
```
/skills-hub list
/skills-hub search python
/skills-hub show coding
```

## `/skills`

Search and manage installed skills. CLI-only. Prints the skills directory
(`~/.slermes/skills`) and supports `search` / `search-hub <query>` and `install <slug>`.

```
/skills [search <query>|search-hub <query>|install <slug>]
```

## `/bundles`

Lists skill bundles from the bundles directory under the Slermes home.

```
/bundles
```

## `/curator`

Background skill maintenance: `status` (default), `run` (triggers a curator review of
the last tool result), `pause`, `resume`, `help`. State is persisted by the handler.

```
/curator [status|run|pause|resume|help]
```

## `/reload-skills`

Re-scans the skills directory (`~/.slermes/skills`) for changes so new or modified
skills are picked up without restarting.

```
/reload-skills
```
