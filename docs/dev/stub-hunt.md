<!-- PARITY:AUTO -->
| PORTED  | 21,544 / 50,359 (42.8%) |
| REAL_GAP| 28,773 (57.1%) — no N/A |
|  ├ DA-4 stubs | 212 |
|  └ Genuine gaps | 28,561 |
| PARTIAL | 42 (0.1%) |
| BOOTLEG | 8 |
| **Watercup** | 5,928 PASS / 8,909 (66.5%) · 1239/2354 ported match · INFORMATIVE 1234/1563 · 791 placeholder-only gates are not evidence · 971/5187 gap mismatch |
**Phase (v673):** PORT phase

**Upstream sync:** 0 ahead / 0 behind (last merge no upstream remote configured (origin only))

_Generated 2026-12-14T09:49:22Z from live scanner + watercup oracle — do not edit by hand._
<!-- /PARITY:AUTO -->

# Stub hunt

A census of every live red area whose cause was `ModuleNotFoundError`, `ImportError` or `NameError` -- i.e. the oracle could
not build the object under test. 43 areas, 539 mismatched cases.

**These are not port defects until proven.** In every case fixed so far the C was right and the instrument was stale, because
upstream reorganised (module moved, module became a package, helper consolidated elsewhere) and the oracle's stub list did
not follow.

Reproduce the census:

    for a in $(cut -f1 .testbin/stubhunt1.tsv); do ./.testbin/grade.exe --only "$a" | tail -n +2; done
    grep -ho "No module named '[^']*'" .testbin/grade_*.verdict | sort | uniq -c | sort -rn

## Fixed

| area | before | after | cause |
| --- | --- | --- | --- |
| `gw_session_store_flow` | 22 | **0** | `usage_warm_until` never bound; the import only worked once the QUARRY was on `sys.path` |
| `backup_flow2` | 14 | 6 | `HOST_MANAGED_ROOT_DIRS` never bound |
| `gateway_agent_flow2` | 8 | 4 | `deliver_notice_clear` never bound |
| `left_core_migration` | 153 | **0** | module became a package; enumerate with `pkgutil`, do not list submodules by hand |
| `vision_analysis_flow` | 39 | **0** | `tools/url_safety.py` -> `utils/url_safety.py` |
| `browser_tools_flow` | 29 | 1 | `browser` moved to top level; plus one real C fix (`browser.session_cloud`) |
| `tool_executor_flow` | 19 | 8 | helpers consolidated into `tools/context.py` |
| `context_budget_flow` | 25 | 19 | helpers moved to `tools/results.py` |
| `commands_flow3` | 38 | 25 | `normalize_command_name` not extracted; then real gap F7 |
| `context_compressor_tail_flow2` | 19 | **0** | helpers moved to `tools/results.py`; same stub objects, new module |
| `session_controls_flow` | 5 | **0** | `client_problem` extracted from the quarry (C computes it locally) |
| `gateway_migrate_flow2` | 24 | 4 | `SHARED_LISTENER_MIRROR_PLATFORMS` + `SERVED_PROFILE_MIRROR_PLATFORMS` + `profile_is_parked` seam |
| `tui_methods_flow` | 13 | 11 | `tools.mcp.common` alias |

## Known mechanism, not yet applied

- **Bind the real object, not a silent stub.** `except: pass` around the import hides the reason; log it while working.
- **Quarry before installed hermes.** A helper import can resolve to `AppData\Local\hermes\installs\...\workspace`
  instead of the quarry and report a symbol "missing" that the quarry has. Put the quarry on `sys.path` first, in the same
  scope as the import.
- **Once `hermes_cli` is imported from the install, a later path insert cannot win** (`gateway_agent_cli_flow`, 17, open).
  The bootstrap has to run before any import of it; a module-level purge was tried and did not change resolution.
- **Heavy modules cannot be imported to bind a helper.** `agent.tool_executor` fails to import, so `release_replaced_skill_view`
  must be AST-extracted from the quarry file (pattern: `_exec_nodes([node], path, ns)`, already used for `PERSIST`/`COMPRESSOR`
  in `oracle_session_controls_flow.py`).
- **A silent bind is not a seam.** `_archive_backend` records nothing; a recording stub demands a script the fixtures never had.

## Open, with the missing object

| area | cases | missing |
| --- | --- | --- |
| `main_cli_flow3` | 25 | `hermes_cli.profiles_run_elsewhere.run_elsewhere_refusal` -- F10, a refusal path nothing models |
| `photon_auth_flow2` | 25 | `mkdir_under_hermes_home` -- F9, a helper-modelling decision |
| `gateway_migrate_flow2` | 4 | TypeError in a later collaborator, not yet identified |
| `tool_result_processing_flow` | 23 | `release_replaced_skill_view(s)` (needs extraction) + `tools.interrupt.request_yield` |
| `gateway_agent_cli_flow` | 17 | `usage_warm_until` (installed-hermes resolution) |
| `cli_py_flow` | 19 | `hermes_cli.commands.registered_command_key`, `.resolve_command` |
| `rest_revive2` | 18 | bound `NOT_RUNNABLE_ERROR`; next cause `RuntimeError` |
| `context_references_flow3` | 15 | `inspect_git` + `tools.context` |
| `platforms_base_flow3` | 14 | `tools.context` |
| `run_notifications_flow3` | 13 | `agent.completion_notices` |
| `tui_methods_flow` | 13 | `tools.mcp` |
| `plugins_cmd_flow` | 11 | `hermes_cli.plugin_identity` |
| `prompt_caching_flow` | 11 | `hermes_typing`/`hermes_time` |
| `verif_evidence_flow2` | 11 | `tools.context` |
| `w9_executionid_8a3a66` | 11 | unknown |
| `discord_adapter_flow13` | 10 | `speech` package |
| `session_transcript_subagent_flow2` | 10 | `agent.subagents` |
| `fallback_cooldown_flow` | 9 | `hermes_time` |
| `platforms_base_flow2` | 7 | `speech` package |
| `skills_tool_flow` | 7 | `tools.context` |
| `sqlite_messages_flow` | 7 | bound `SUPERSEDED_ORIGINAL_SQL`; next cause `KeyError` |
| `chat_completion_helpers_flow3` | 5 | `browser` |
| `matrix_adapter_flow3` | 5 | bound `approval_is_list_only`; next cause `ImportError` |
| `memory_manager_flow3` | 5 | `_without_provider_invisible_display_data` (no `ns[...]` anchor) |
| `gateway_run_flow2` | 4 | `agent.completion_notices` |
| `run_inbound_flow3` | 1 | `gateway.stop_processes` |
| `tui_methods_kanban_flow` | 1 | `urandom` on an unknown module |

## Where the hunt stands

Closed (green, sweep MATCH): `left_core_migration`, `vision_analysis_flow`, `gw_session_store_flow`,
`context_compressor_tail_flow2`, `session_controls_flow`, `skills_tool_flow`, `verif_evidence_flow2`,
`run_notifications_flow3`, `rest_revive2`, `context_references_flow3`.

Improved but still red: `browser_tools_flow` 29->1, `commands_flow3` 38->25 (F7), `tool_executor_flow` 19->8,
`context_budget_flow` 25->19, `gateway_migrate_flow2` 24->4, `platforms_base_flow3` 14->1, `tui_methods_flow` 13->11.

Two of the closed areas contained **real port defects**, not just stale stubs:

- `rest_revive2` -- F12: `_forward_relay_fronted_run` dispatched paused/disabled jobs (no `is_job_runnable` gate).
- `context_references_flow3` -- F11: `_expand_git_reference` expanded git refs on a host where git is unusable, with the
  `GHSA-7x36-8jrh-v4pw` filter guard sitting behind the missing gate.

Both were invisible until the oracle around them was repaired, and F11 additionally needed a fixture case for a branch that
**no fixture had ever reached**.

## A trap worth naming: the sweep keys on the oracle

`NEEDS_PYTHON: oracle changed since the expectation was recorded` is what a diagnostic-only oracle edit produces. Editing 21
oracles to print the trace divergence index moved 38 areas to `NEEDS_PYTHON` -- not a regression, just invalidated keys.
Re-record, then sweep. Quoting that count as parity is a lie of the same shape as the `MATCH=0 NEEDS_PYTHON=<all>` trap.
