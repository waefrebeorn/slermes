<!-- PARITY:AUTO -->| PORTED  | 23,436 / 55,438 (42.3%) |
| REAL_GAP| 31,949 (57.6%) — no N/A |
|  ├ DA-4 stubs | 223 |
|  └ Genuine gaps | 31,726 |
| PARTIAL | 53 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 43 PASS / 99 (43.4%) · 43/99 ported match · INFORMATIVE 43/99 · 0 placeholder-only gates are not evidence · 0/0 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-22T05:36:40Z from live scanner + watercup oracle — do not edit by hand._<!-- /PARITY:AUTO -->

# Hermes vs Slermes — usage/workflow gap board

Measured 2026-12-20T03:10Z from the current trees on this box. Every number
below is from a command run in this session; none is copied from a stale
`PARITY:AUTO` banner. This is a **gap assessment**, not a claim that the port
is a finished competitor.

Reference: `C:/Users/eman5/hermes-agent` (Python Hermes)
Port: `C:/Users/eman5/slermes` (`slermes.exe` 0.15.1-slermes, 39 MB)

## 1. The two products, by measured surface

| Surface | Hermes (reference) | Slermes (port) | Verdict |
|---|---|---|---|
| Top-level CLI subcommands | **73** (`python -m hermes_cli.main --help`) | **15** listed by `slermes --help` | discoverability gap; more commands work than the help admits |
| Slash-command registry | **91** `CommandDef` names in `hermes_cli/commands.py` | **83** entries in `CLI_COMMAND_REGISTRY` | 20 name-set differences; some are aliases |
| Builtin tools | **62** in `toolsets.BUILTIN_TOOL_NAMES` | **144** registered (`slermes tools`) | 1 Python name absent (`browser_exec`); 83 C-only names (fine-grained browser tools etc.) |
| MCP server | reference server | `mcp-serve` verified: `initialize` + `tools/list` + `tools/call` | works; one tool name missing (below) |
| Default first-run chat | works with configured provider | **fails fast** with onboarding instead of stub/hang (one-shot and interactive) | clean home exits 2 with `No provider configured` + `slermes setup`; `setup` then chat with a configured provider works |
| Runtime Python needed | yes, by definition | none (C11 binary) | structural advantage |
| DLL dependencies | packaged by Hermes installer | binary needs the winlibs/MSYS2 DLL closure on PATH | packaging gap |

### Measured command/tool checks

```text
$ slermes.exe --version
WuBu Slermes v0.15.1-slermes
Build: Dec 19 2026 21:44:36

$ slermes.exe tools
Registered tools (144)

$ python scripts/check_tool_parity.py
C registry     : 144 tools
Python builtin : 62 tools
missing in C   : 1
    browser_exec
tool parity: FAIL (1 builtin name unreachable)
```

The remaining missing name is not a wiring gap:

- `manage_connections` has a faithful C implementation at
  `src/tools/connectors/tool.c:421` (`w19_tool_6f4666_manage_connections`).
  During this assessment it was registered through a JSON adapter in the same
  module; MCP now returns
  `{"kind":"managed","action":"status","targets":[]}` for
  `tools/call manage_connections {"action":"status"}`.
- `browser_exec` has no C implementation. Slermes exposes 17 fine-grained
  `browser_*` tools instead. The Hermes tool contract is one Python sandbox
  call (`browser_exec`) that composes those steps; reproducing it needs the
  code-execution sandbox + browser helper API, not an alias.

## 2. Workflow matrix — what a user can actually do

Status values: **VERIFIED** = executed in this session; **FAIL** = executed
and failed; **NOT TESTED** = no safe non-interactive probe was run.

| Workflow | Hermes | Slermes | Evidence |
|---|---|---|---|
| Build native binary | n/a | VERIFIED | `make -j8 slermes` rc=0; 39 MB exe |
| Version/help | VERIFIED | VERIFIED | both rc=0 |
| Tools listing | VERIFIED | VERIFIED | 144 tools |
| MCP HTTP server | reference | VERIFIED | JSON-RPC `initialize`, `tools/list`, `tools/call` on :9100 |
| MCP simple tool execution | reference | VERIFIED | `strip_ansi` returns `"original_length": 12` / `"stripped_length": 3`, matching Python integers |
| First-run provider config | `setup`, `model`, `auth` | `setup`/`init` exist; no `auth` top-level; default is stub | `~/.slermes/config.yaml` = `provider: openai`, `model: stub-model`, `base_url: http://127.0.0.1:8899/v1` |
| One-shot chat | VERIFIED (Hermes runs this session) | VERIFIED with a configured custom endpoint; clean/stub config now exits 2 with onboarding | `slermes "Reply with exactly SLERMES_OK"` → `SLERMES_OK` on a temp home with `provider: primeintellect`, after the TLS body-write fix; clean home rc=2 onboarding (54c5dc4d57) |
| Interactive CLI | reference | exists | `slermes` enters line-editor loop |
| TUI | reference TUI | exists (`--tui`, ncurses) | not smoke-tested |
| Gateway | reference multi-platform | starts but no platforms | `gateway` → `TELEGRAM_BOT_TOKEN not set` + `No platforms could be started` |
| Cron | reference scheduler | basic | `cron` → no jobs; env-driven jobs only |
| Sessions | `sessions` subcommand | status says no DB | `slermes sessions` → `No session database available` |
| Model/config inspection | `model`, `config` | works | `slermes model`, `slermes config` rc=0 |
| Memory | `memory` subcommand | status/help only | `slermes memory` prints usage |
| Skills | search/install/manage | list/instructions only | `slermes skills` is a status page |
| Plugins | install/list/validate | list only | `plugins list` → directory not present |
| Secrets | external sources | usage only | `slermes secrets` prints `/secrets` usage |
| Insights/usage | reference | works | `slermes insights`, `slermes usage` rc=0 |
| Dashboard/webapp/desktop | reference | commands absent from help | `dashboard`, `webapp`, `desktop` not exposed in `--help` |

### Commands that are implemented but not discoverable

`slermes model`, `config`, `memory`, `sessions`, `usage`, `insights` all
answered rc=0 even though `slermes --help` lists only 15 commands. The CLI
loop dispatches known subcommands through `commands_resolve()` /
`commands_dispatch()` (`src/cli/cli.c:669-693`), so the real command surface
is the 83-entry `CLI_COMMAND_REGISTRY`, not the 15-line help screen.

Conversely, commands absent from that registry fall through to the model as
chat input. With the stub provider that means a **hang**, not an error:

```text
$ slermes diff --stat
  Unstaged:
   src/hermes_cli/commands.c  | 14 ++++
   src/tools/working_diff.c   | 87 +++++++++++++-----
$ slermes approvals
  Approval mode: ask
  Usage: /approvals status (mode toggle not ported)
```

`/diff` is fully wired (working/staged/all, `--stat`, paths), `/approvals`
status is wired, and `/init` prints the AGENTS.md prompt. The approval mode
toggle is still not ported. `context` and `plan` remain unported and exit
rc=2 with `Command '...' is not ported in this build.`

## 3. Wiring map — code exists, exposure does not

| Artifact | Count | Meaning |
|---|---:|---|
| `cmd_*` command functions in `src/` | 274 unique names | handlers exist across CLI/TUI/gateway modules |
| Hermes top-level names with a `cmd_*` function | 42 / 73 | more than half have a C handler somewhere |
| `CLI_COMMAND_REGISTRY` slash entries | 83 | reachable through `/name` or `slermes name` |
| Python `CommandDef` names | 91 | 20 name-set differences from C |
| Registered C tools | 144 | tools/list and `slermes tools` |
| Python builtin tool names absent from C | 1 | `browser_exec` |
| `manage_connections` implementation | present + registered | `src/tools/connectors/tool.c:421`, wired in this assessment |

This is the "wire everything up" backlog: the port has many handlers, but the
front door, registry and help surface expose fewer than exist. Wiring should
be preferred over re-porting when the handler is already present and gated.

### Wiring landed during this assessment

- `manage_connections` is registered (`registry_init_connectors` in
  `src/tools/connectors/tool.c`, called from `registry_init_all.c`), with a
  JSON adapter that preserves the port's value-for-value entry point.
  Verified through MCP; tool count 143 -> 144.
- `strip_ansi` / `strip_unicode_tags` now serialize length fields with
  `json_int` instead of `json_new_number`; verified through MCP as `12` / `3`.
- `make -j8 slermes` rc=0 after both changes; `check_tool_parity.py` now
  reports only `browser_exec` missing.
- `slermes --help` now advertises `commands [page]`; the paged slash registry
  is reachable top-level (`slermes commands 1` … `5`, page 5/5).
- **TLS POST body send** (`lib/libhttp/http.c`): `SSL_write` was called once
  with the whole buffer and any positive partial result was treated as a full
  send; the next write then failed with `SSL_ERROR_SSL`. Replaced with a
  record-sized loop (`ssl_send_all`, 16 KiB chunks) on both request paths.
  This was the actual `HTTP request failed` cause for every large
  chat-completion POST.
- **Custom provider trust** (`src/agent/provider_metadata.c`): `provider:
  openai` with a non-OpenAI `base_url` correctly refused to send the key
  (`provider-security`). Any custom provider listed in the metadata table now
  trusts its own `base_url`; the shortcut provider entry and the
  `PrimeIntellect/INTELLECT-4` model row were removed so setup and model
  defaults stay provider-neutral.
- **Onboarding** (`src/main.c`, `src/cli/cli.c`,
  `src/hermes_cli/config_setup.c`): clean homes exit 2 with a generic
  `Run: slermes setup` / provider-key hint. `slermes setup` and
  `/setup` remain the single provider-neutral path; the removed
  `--primeintellect` flag now prints a redirect instead of silently ignoring
  the user's choice.

## 4. Honest gate state (do not mistake PoP for parity)

Current `gate.json` classification census over 22,472 gates:

```text
STUB_GATE 8539   DUPLICATE 4271   GAP 3872   REAL_GAP 3169
PORTED 1755      GREEN 677       GATE_DEFECT 123
DIVERGENT 48     NON_DISCRIMINATING 13   DEAD_PATH 5
```

Latest result per gate from `tests/watercup/build/results.jsonl` (22,472
unique gates; 29,662 historical rows):

```text
ok:  1,871   (8.3%)
bad: 20,601  (91.7%)
```

Most `bad` rows have `mismatches: 0` — they are build/link/harness failures,
not value mismatches. That makes the result file a **machinery** scoreboard,
not a behavior scoreboard; the behavior evidence remains the 677 GREEN gates
plus the fresh MATCH reruns. It also means the common claim "42.8 % ported"
is not a product-parity number: `tests/parity_reality.py` measures **17,647
implemented / 45,257 features (39.0 %)**, 352 placeholders, and **27,258
missing entirely**.

Other instrument facts measured now:

- `tests/check_dead_ports.py`: 2,165 PoP-tagged C files, 0 dead files, but
  **1,926 claims with unresolved definitions across 480 files**.
- `scripts/check_flow_trace.py`: 57 entries, rc=1, three entries point at
  **missing files** (`browser_launcher_flow.c`, `gateway_inbound_flow2.c`).
- `scripts/audit_oracle_registry.py`: 405 registry ports, 373 complete,
  **32 broken** (`watercup_web_auth`, `watercup_json_escape`, and 30
  harness/oracle pairs with no candidate).
- `tests/workflow_audit.py`: 8 workflows, **7 broken** in a clean MSYS shell
  because the Python resolver is not discoverable and the audit builds empty
  `""` commands; this is a developer-workflow defect, not a user-feature
  result.

## 5. Gap priority to be a true competitor

Order is by user-visible cost, not by source bytes.

### P0 — A new user can get an answer

1. **Real first-run provider path.** Replace the checked-in stub default
   (`stub-model`, localhost:8899) with a setup flow that writes a real
   provider/model/base_url, validates the key, and makes `doctor` test a
   round-trip. `slermes "hello"` must return a model answer on a clean home.
   **Progress:** the request path now works end-to-end; two root causes were
      fixed during this pass (see §3). A temp home configured with a generic
      custom provider returns `SLERMES_OK`. Explicit onboarding now works:
      `slermes setup` writes a provider-neutral config and `.env`; fresh homes
      with only `SLERMES_HOME` or only `HERMES_HOME` were verified to chat after
      a path resolution fix. The remaining gap is the bare default: a clean
      `~/.slermes` still starts on the stub until setup is run.
      Exit criterion: fresh `SLERMES_HOME` -> setup -> one-shot chat, no manual
         YAML editing — met for the generic wizard path; bare default still needs
         the wizard/first-run path. Remaining security step: Windows reports the
         generated `.env` as 0644 (the `chmod` call is not effective there), so
         ACL hardening of the key file is still owed.
2. **One agent loop for every entry point.** CLI one-shot, slash commands,
   gateway turns, MCP `tools/call`, and API-server chat must all reach the
   same loop with session persistence, streaming, approvals, and compaction.
   Exit criterion: the same scripted prompt over CLI and MCP produces the same
   session record and tool trace.
3. **Runtime packaging + honest front door.** Bundle the DLL closure beside
   `slermes.exe`, fix the `.hermes` log path in `slermes logs`, make `--help`
   list the commands the dispatcher actually accepts, and make every unknown
   command exit non-zero immediately. Exit criterion: `slermes --version`
   works from a stripped PATH; `slermes nonsense` exits 1 with usage in <1 s.

### P1 — The workflows people use daily

4. **Close the command exposure gap.** `/diff` is wired, `/approvals`
   status prints the mode, and `/init` prints the AGENTS.md prompt; the
   approval mode toggle, `context`, `plan`, `login`, `mcp`, and `loop`
   still need wiring or an honest error. Add
   `sessions`, `model`, `config`, `memory`, `skills`, `plugins`, `secrets`
   to the help surface. Exit criterion: command audit has 0 hangs and 0
   unrecognized builtin names.
5. **~~Register `manage_connections`~~ — DONE.** Registered through the
   registry adapter in `src/tools/connectors/tool.c`; MCP
   `tools/call manage_connections {"action":"status"}` returns
   `{"kind":"managed","action":"status","targets":[]}`. `check_tool_parity`
   now reports only `browser_exec` missing. Keep the adapter call in the
   product smoke test so it cannot regress silently.
6. **Implement or explicitly retire `browser_exec`.** If the code-execution
   sandbox can host the browser helper API, add it; otherwise document that
   Slermes exposes `browser_*` tools instead and make the tool-search layer
   translate the name. Do not register a fake alias that returns a constant.
7. **~~Fix numeric fidelity in tool output~~ — DONE.** `strip_ansi` and
   `strip_unicode_tags` now build length fields with `json_int`; MCP returns
   `12` / `3` instead of `12.0` / `3.0`. Extend the same audit to every tool
   handler that emits count/length fields.
8. **Make gateway and cron configurable.** A fresh gateway currently dies
   with "no platforms"; the setup wizard must accept platform tokens and
   persist them, and `cron` needs a job store rather than an env-only list.
9. **Sessions/persistence product path.** `sessions` reports no DB on a
   machine with a `~/.slermes/sessions` directory; wire the SQLite store and
   expose list/resume/export/prune. This is the memory of the product.

### P2 — Extension and interface parity

10. **Skills, plugins, secrets, memory management.** The status pages exist;
    the install/search/sync/approve paths do not. These are the sticky
    workflows that make Hermes feel like an agent rather than a chat wrapper.
11. **Dashboard/webapp/desktop.** Hermes has `dashboard`, `webapp`, `serve`,
    `desktop`; Slermes has the implementations in `src/cli`/`src/gateway` but
    not the product commands. Expose the safe ones and smoke them.
12. **TUI and ACP smoke tests.** Both are built; neither has an end-to-end
    protocol test in this board. Add one scripted TUI turn and one ACP
    initialize/turn.

### P3 — Instrument honesty (parallel, not a substitute for P0)

13. **Stop treating PORTED as parity.** Make classification depend on a
    fresh cup verdict (or at least a real harness that calls the port), the
    way `watercup_truth.py` already computes it. 8,539 STUB_GATE and 1,755
    PORTED claims are not evidence.
14. **Repair the machinery before chasing value mismatches:** 20,601 latest
    non-ok gate rows, 32 broken oracle pairs, 1,926 unresolved definitions,
    and 3 dead flow-trace files. Exit criterion: every gate row carries a
    reason class (`build`, `harness`, `twin`, `value`) and the build/harness
    classes are zero before a divergence count is reported.
15. **Re-measure, don't repeat stale numbers.** The 49 s vs 1.39 s backup
    probe is old; re-run it before quoting performance.

## 6. Recommended first lane

Take **P0.1 + P0.2** first: a clean-home setup that produces a real provider
config, then a single scripted prompt executed through CLI and MCP with the
same session record. That converts the product from "143 tools registered and
a binary that starts" into "a user can ask a question and get an answer",
which is the entry condition for every other priority.

P1.4 (command hang/exposure) and P1.5 (`manage_connections`) are the next
cheapest verified wins; P3.13-14 should run in parallel because it protects
every later claim from being another false green.

## 7. Re-run recipe

```bash
# CLI / tools
/c/msys64/usr/bin/bash -lc 'cd /c/Users/eman5/slermes && ./slermes.exe --help && ./slermes.exe tools'

# Tool-name parity
python scripts/check_tool_parity.py

# Feature reality
python tests/parity_reality.py

# Gate classification census (JSON gate.json)
# (Python one-liner over tests/watercup/gates/*/gate.json)

# Latest per-gate result truth
# (Python one-liner over tests/watercup/build/results.jsonl, keep last row per gate)

# Instruments
python tests/check_dead_ports.py
python scripts/check_flow_trace.py
python scripts/audit_oracle_registry.py

# Hermes reference surface
C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe -m hermes_cli.main --help
```
