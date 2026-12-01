# Modules that left the quarry

Some areas grade RED because the **reference itself moved**, not because the port is wrong. This file keeps that
distinction, dated from the commits, so a red count can be read honestly.

Generated from `.testbin/reds5.tsv` (census of 2026-12-01) plus `git log --diff-filter=D` on each missing path.

## Class A — the module left core entirely (NOT measurable against the quarry)

Upstream is moving platform integrations out of the core tree into separate "Hermes Labs" plugin repositories. When that
happens the oracle's target file is deleted; no amount of port work makes the area gradeable, because there is no reference
in `~/hermes-agent` any more.

| upstream commit | date | what left core |
|---|---|---|
| `cad3ea20c733` | 2026-11-24 | Feishu / Lark -> feishu Hermes Labs plugin |
| `fdba7e748c`  | 2026-11-24 | Google Meet + the Teams meeting pipeline -> official catalog plugins |
| `69330b0988`  | 2026-11-24 | DingTalk -> dingtalk Hermes Labs plugin |
| `449a353522`  | 2026-11-24 | QQ Bot -> qqbot Hermes Labs plugin |
| `880c95e7fa`  | 2026-11-24 | Weixin -> official weixin plugin |
| `1cf261a8cd`  | 2026-11-26 | WeCom -> wecom Hermes Labs plugin |

**28 areas** resolve entirely into those trees:

```
cn_0760b3e14f cn_1978b51517 cn_23f115c7d5 cn_36c6acdf64 cn_405f7929b1 cn_5f6deb5549 cn_79db0ebe9f
cn_a0b4567d4c cn_a7309cf7dc gmeetjson microsoft_graph_auth w19_graphauth_31d6da w19_openaiclie_7f783c
w20_audiobridg_4173c4 w20_models_59cc22 w20_server_266a25 w20_wecomcrypt_8809d5 w21_gatewayenv_2a9ae5
w21_register_55dd31 w21_registry_5bbc35 ... (see .testbin/out_of_core_areas.json for the current list)
```

(exact current membership: `python -c "import json;print(json.load(open('.testbin/out_of_core_areas.json')))"`)

What would restore measurement: vendor the corresponding Labs plugin next to the quarry and point `SLERMES_QUARRY`, or
declare these areas out of parity scope. **Neither has been decided here — the gap is named, not closed.**

## Class B — the module moved or was split (repairable, and repaired)

These were pure measurement failures: the oracle hardcoded an old path, the file was gone, the oracle died with
`FileNotFoundError`, and the area graded SILENT while the port was untouched.

| upstream commit | date | move |
|---|---|---|
| `775a797e2a` | 2026-11-30 | `tools/mcp_tool_*.py` + `tools/mcp_liveness.py` + `tools/mcp_oauth_*.py` -> package `tools/mcp/` |
| `42866787a1` | 2026-11-30 | `tools/transcription_*.py`, `tools/tts_tool_*.py`, `tools/neutts_synth.py`, `tools/voice_*.py`, `tools/wake_word_engines.py` -> `speech/` |
| `55866ee0fb` | 2026-11-30 | `tools/browser_launcher.py`, `browser_lightpanda.py`, `browser_session_cdp.py`, `browser_session_sandbox.py`, `browser_supervisor_frames.py` -> `browser/` |
| `4ae91d1a13` | 2026-11-30 | the delegation runtime (`tools/delegate_tool_*.py`, `delegation_redaction.py`, `async_delegation_worker.py`) -> `agent/subagents/` |
| `9c5fe135c6` | 2026-11-30 | `tools/tool_progress_relay.py` -> `tools/context.py` |
| `a584aefdd0` | 2026-11-30 | `tools/tool_output_truncate.py` merged into `tools/tool_output_limits.py` |
| `0a5e1935b5` | 2026-11-30 | `tools/xai_http.py` credentials -> `hermes_cli/auth_xai.py` |
| `b4f52550a4` | 2026-11-28 | `hermes_cli/left_core_migration.py` -> a package, one module per job |
| `5829608b49` | 2026-11-25 | `plugins/model-providers/{gemini,solstice}/*` -> `plugins/model-providers/google/` |

The fix is `tests/quarry_paths.py`: oracles call `quarry_src("<old path>")` instead of building
`PYROOT + "/<old path>"`, and the module keeps a `RENAMES` table of verified old -> new paths plus a unique-basename
fallback. An unmapped path raises with the candidates it considered, so the next move names itself instead of surfacing as
a silent area.

**Rule for future moves:** never patch an oracle to a guessed path. Take the rename from
`git log --diff-filter=D --name-status -- <path>` (or `git show --stat <commit> | grep '=>'`), add it to `RENAMES`, and let
the resolver be the single place that knows where a module lives.

## Class C — the oracle named the old MODULE, not just the old path

A path swap is not always enough. Three delegation oracles loaded their target by **module name** as well:

    pkg("agent"); stub("tools.delegate_tool_auto_resume", ...)
    live = load("tools.delegate_tool_registry", "tools/delegate_tool_registry.py")

After `4ae91d1a13` the module is `agent.subagents.registry`, and the file lives inside a package, so a bare
`spec_from_file_location(name, path)` also breaks package-relative imports. The repair is three-part: register
`agent.subagents` as a package, rename every stub target, and load the module under its NEW dotted name.

Green after that: `w16_delegateto_e7d732` and `w16_delegateto_dd6882` (bake green, record green, sweep MATCH).

**Still open:** `w16_delegateto_2d04d4` — its `child_run` stub replaces the module, but `spawn.py` imports `_ChildRun` (a
class) from it, so the stub has to carry a real stand-in with the same behaviour. A synthetic class would change what the
gate measures, so it is left red with the reason rather than patched into a false green.

## Class D — the reference module was DELETED, and nothing replaced it in the quarry

Three areas point at files that no longer exist anywhere in the quarry:

| area | oracle `SRC` | removed by |
|---|---|---|
| `gemini_native_adapter` | `agent/gemini_native_adapter.py` | `5829608b49` (2026-11-25) |
| `gemini_transport_flow` | `agent/gemini_native_adapter.py` | `5829608b49` (2026-11-25) |
| `w10_geminilong_ef98e5` | `agent/gemini_long_decode.py` | `5829608b49` (2026-11-25) |

`5829608b49` folded the Gemini and Solstice providers into a bundled `plugins/model-providers/google/` package. That
package is **not in this checkout** (`plugins/model_providers/` does not exist here), so unlike Class B there is no second
path to re-point at: the reference is simply gone. Upstream keeps the old names only as `sys.modules[...] = None`
blockers in `tests/providers/test_google_cutover_surface.py`, which proves the intent — they must not be importable.

Consequence: these three areas are **out of parity scope**, not red. No amount of C work turns them green, and stubbing
the target would measure the stub. The ported C stays where it is (it is exercised indirectly through `auxiliary_client`
and the transport areas, whose `SRC` files still exist); what is withdrawn is the *claim* of a gate.

Repairing them requires the google plugin source to land in the quarry (or a second checkout of it). When it does, add the
path to `RENAMES` and the areas become measurable again with no oracle edits beyond the `SRC` line — which is why the
resolver, not the oracle, is the place the mapping lives.

**Method note.** The distinction that matters when triaging a missing reference is *moved* (Class A/B: the file exists
somewhere in the quarry, so a resolver fix revives the area) versus *removed* (Class D: nothing to resolve to, so the area
leaves the parity set and the removal commit goes in this table). Both look identical from a `FileNotFoundError`. Tell
them apart with `git log --diff-filter=D -1 -- <path>` and then a `find` for the basename anywhere under the quarry; if the
removal commit's message names a destination package that is absent from the checkout, it is Class D.

## Second pass, 2026-12-01 — classifying by evidence instead of by list membership

The `oracle_load_audit` run found **100 of 2514 oracles dying while loading**. Class A/B was already written down; what was
missing was the *application* of it, so those areas kept a `RED` badge that read as port debt. Both halves were done:

- **Class A/D, now applied — 38 areas quarantined** (`tests/oracle_quarantine/`): every `feishu_adapter_flow{,2..15}`,
  the seven `cn_*` gateway/card areas, `w19_adapter_5d2c00`, `w20_{models,server,store}`, `w21_{gatewayenv,register,
  registry}`, `w22_{crypto,runtime}`, all four `w24_*`, `w26_subscripti_920391` and `w29_adapter_91f75f_p{1,2}`.
  Evidence per area, removal commit and destination repo are in `tests/oracle_quarantine/MANIFEST.md`; each row's sha and
  date come from `git log --diff-filter=D -1 --date=short -- <path>`, and the destinations are quoted from the quarry's own
  `plugin-catalog/*.yaml`. The stale `.testbin/expected/<area>.*` verdicts were deleted with the move (762 files), because a
  recorded verdict for a reference nobody can re-derive is what makes such an area grade GREEN or RED forever.
- **Class B/C, now applied — 18 areas re-pointed, none quarantined**: the `tools/*` families that moved to `speech/`,
  `browser/`, `agent/subagents/` and `tools/mcp/` were repaired in the resolver (nine `RENAMES` rows added or corrected)
  and, where the oracle named the module rather than the path, in the oracle's import and stub targets. One correction is
  worth calling out because it was invisible: `tools/transcription_common.py` mapped to `speech/transcription/__init__.py`,
  a docstring-only file, so every STT oracle loaded a module with none of the names it needed and printed a clean
  "0 cases, 0 mismatches" — a green badge over zero measurements. It maps to `settings.py` now.

Census before/after the pass: `RED 168 -> 122`, `QUARANTINED 16 -> 54`, `GREEN 2323 -> 2331` (eight of those greens are
outside this list: they share the `transcription_common` resolver row). `oracle_load.tsv` no longer lists any of the 56
areas as `UNMEASURED`. What this pass did **not** do is re-bake the C harnesses, so the 18 re-pointed areas keep their
previously recorded verdict until the next grading run; the case counts they now measure are listed in the MANIFEST.
