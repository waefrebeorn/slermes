# Quarantined oracles

An oracle lives here when its *reference* no longer exists in the quarry, so nothing it measures can be re-derived and no
C work can turn it green. These are not failures and not "in progress": they are outside the parity set.

The distinction that decides entry (see `docs/dev/reference-moved.md`, Classes A–D):

- **moved** — the file still exists somewhere under the quarry under a new path or basename. Fix `RENAMES` in
  `tests/quarry_paths.py` and the area comes back with no oracle edit. These stay in `tests/`.
- **removed** — the file is gone and its replacement is a separate repository or an absent plugin package. The oracle is
  quarantined here, so the census counts it as *quarantined* rather than as a red area that looks like port debt.

Quarantine, not deletion: the fixture and the oracle are the only record of what that path used to do, and the C module
still ships. Moving the file back into `tests/` — plus a `RENAMES` row if the reference ever lands in the quarry — restores
the gate unchanged.

Everything the area owned moves here together — `oracle_<area>.py`, `fixtures/<area>.jsonl` and, when it had one,
`expected/<area>.expected`. Leaving the recorded verdict behind in `.testbin/expected/` is what makes a removed reference
grade GREEN or RED forever: the scan finds a verdict nobody can re-derive. `tools/areas.c` scans this directory and badges
the area `QUARANTINED` before any other rule, so a stale `.expected` cannot outvote the quarantine.

| area | reference that was removed | upstream commit | date | where it went |
|---|---|---|---|---|
| `gemini_native_adapter` | `agent/gemini_native_adapter.py` | `5829608b49` | 2026-11-25 | bundled `plugins/model-providers/google/` package, not in this checkout |
| `w10_geminilong_ef98e5` | `agent/gemini_long_decode.py` | `5829608b49` | 2026-11-25 | same cutover as above |
| `gmeetjson` | `plugins/google_meet/_jsonfile.py` | `fdba7e748c` | 2026-11-28 | Google Meet moved to a separate Hermes Labs plugin repo |
| `w6_feishulark_1501ff` | `tools/feishu_lark.py` | `cad3ea20c7` | 2026-11-28 | Feishu/Lark moved to a separate Hermes Labs plugin repo |
| `w20_audiobridg_4173c4` | `plugins/google_meet/audio_bridge.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |
| `w19_openaiclie_7f783c` | `plugins/google_meet/realtime/openai_client.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |
| `cn_1978b51517` | `plugins/platforms/feishu/adapter_choice_cards.py` | `?` | 2026-11-28 | separate Hermes Labs plugin repo |
| `w22_feishuadmi_eb8884` | `plugins/platforms/feishu/feishu_admission_diagnostics.py` | `?` | 2026-11-28 | separate Hermes Labs plugin repo |
| `w30_feishucomm_6493fb_p1` | `plugins/platforms/feishu/feishu_comment.py` | `?` | 2026-11-28 | separate Hermes Labs plugin repo |
| `w30_feishucomm_6493fb_p2` | `plugins/platforms/feishu/feishu_comment.py` | `?` | 2026-11-28 | separate Hermes Labs plugin repo |
| `w20_wecomcrypt_8809d5` | `plugins/platforms/wecom/wecom_crypto.py` | `?` | 2026-11-28 | separate Hermes Labs plugin repo |
| `microsoft_graph_auth` | `plugins/teams_pipeline/graph_auth.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |
| `w19_graphauth_31d6da` | `plugins/teams_pipeline/graph_auth.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |
| `cn_a0b4567d4c` | `plugins/teams_pipeline/graph_client.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |
| `w33_pipeline_540ecf_p1` | `plugins/teams_pipeline/pipeline.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |
| `w33_pipeline_540ecf_p2` | `plugins/teams_pipeline/pipeline.py` | `fdba7e748c` | 2026-11-28 | Google Meet + Teams plugin repo |

`gemini_transport_flow` points at the same removed adaptor but is **not** quarantined here: it also drives
`agent/transports/*`, which still exist, so it is re-pointed rather than withdrawn.

## What keeps this honest

- The scan tooling counts a quarantined area separately from `RED`. A red area means "measured and diverging"; a
  quarantined area means "not measurable". Collapsing the two is how a repo ends up with a wall of red that nobody can
  attribute, and with green counts that move when files are merely moved around.
- Each row carries the removal commit *and* its commit date, taken from `git log --diff-filter=D -1 -- <path>`, so the
  claim is reproducible rather than remembered.
- The ported C for these paths is untouched. Withdrawing the gate withdraws a *claim*, not a feature; the modules are
  still exercised indirectly through the transport and provider areas whose references remain.

## How these twelve were decided (and one wrong turn worth recording)

They were classified by evidence, in this order, and the third attempt is the one that was right:

1. **Path absent?** `os.path.exists` on the quarry path. Absent for all twelve.
2. **Family still there under another name?** `plugins/platforms/{feishu,wecom}` and `plugins/{teams_pipeline,google_meet}`
   exist but contain **only `__pycache__`** — the sources were deleted, the bytecode was not. That is the strongest form of
   "gone": the directory still looks present in a naive listing.
3. **Do the driven symbols exist elsewhere?** An earlier cut answered "yes, 60–100%" and almost kept these areas in the
   parity set. That answer was junk: the scorer treated every string constant in the oracle as a symbol name, so fixture
   field names (`out`, `exec`, `cached`, `fresh`) matched unrelated functions. Run on symbol sets drawn from real `def`s,
   the same areas peak at 8–45% coverage in the best single file, which is what "the module is gone" looks like.

The tools/* areas with the same class of failure (`tools/transcription_common.py`, `tools/delegate_tool_*.py`,
`tools/browser_session_sandbox.py`) are deliberately **not** quarantined: their families moved into `speech/`,
`agent/subagents/` and `browser/` and the code still exists in the quarry. Those need a per-area multi-file extraction,
which is real work, not a table row.


## Second sweep: the out-of-core plugin tree (38 areas)

These were still counted as `RED` because the removed reference made the oracle die at load, which is not the same claim
as "the C port is wrong". Same decision order as above, with one addition: `git ls-files` in the quarry now contains **no
source** matching `feishu|qqbot|dingtalk|weixin|wecom|teams_pipeline|google_meet` — only `plugin-catalog/*.yaml` pointers,
docs and `tests/hermes_cli/test_left_core_*.py`. The catalog rows name the repositories the sources moved to, so "where it
went" is quoted from the quarry, not remembered.

| area | reference that was removed | upstream commit | date | where it went |
|---|---|---|---|---|
| `feishu_adapter_flow` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow2` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow3` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow4` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow5` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow6` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow7` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow8` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow9` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow10` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow11` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow12` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow13` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow14` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `feishu_adapter_flow15` | `plugins/platforms/feishu/adapter.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `cn_0760b3e14f` | `plugins/platforms/weixin/gateway_env.py` | `880c95e7fa` | 2026-11-28 | `hermes-official-plugins` repo, subdir `weixin` |
| `cn_23f115c7d5` | `plugins/platforms/wecom/gateway_env.py` | `1cf261a8cd` | 2026-11-28 | `hermes-labs-plugins` repo, subdir `wecom` |
| `cn_36c6acdf64` | `plugins/platforms/dingtalk/gateway_env.py` | `69330b0988` | 2026-11-28 | `hermes-labs-plugins` repo, subdir `dingtalk` |
| `cn_405f7929b1` | `plugins/platforms/feishu/dashboard_card.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `cn_5f6deb5549` | `plugins/platforms/qqbot/constants.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `cn_79db0ebe9f` | `plugins/platforms/feishu/adapter_hint.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `cn_a7309cf7dc` | `plugins/platforms/feishu/gateway_env.py` | `cad3ea20c7` | 2026-11-28 | `hermes-official-plugins` repo, subdir `feishu` |
| `w19_adapter_5d2c00` | `plugins/platforms/qqbot/adapter.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `w20_models_59cc22` | `plugins/teams_pipeline/models.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `teams-pipeline` |
| `w20_server_266a25` | `plugins/google_meet/node/server.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `google-meet` |
| `w20_store_ef85f3` | `plugins/teams_pipeline/store.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `teams-pipeline` |
| `w21_gatewayenv_2a9ae5` | `plugins/platforms/qqbot/gateway_env.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `w21_register_55dd31` | `plugins/platforms/qqbot/register.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `w21_registry_5bbc35` | `plugins/google_meet/node/registry.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `google-meet` |
| `w22_crypto_2e84d7` | `plugins/platforms/qqbot/crypto.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `w22_runtime_49223c` | `plugins/teams_pipeline/runtime.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `teams-pipeline` |
| `w24_cli_c07d7e` | `plugins/google_meet/node/cli.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `google-meet` |
| `w24_onboard_d18acb` | `plugins/platforms/qqbot/onboard.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `w24_protocol_13d3cf` | `plugins/google_meet/node/protocol.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `google-meet` |
| `w24_utils_e39793` | `plugins/platforms/qqbot/utils.py` | `449a353522` | 2026-11-28 | `hermes-official-plugins` repo, subdir `qqbot` |
| `w26_subscripti_920391` | `plugins/teams_pipeline/subscriptions.py` | `fdba7e748c` | 2026-11-28 | `hermes-official-plugins` repo, subdir `teams-pipeline` |
| `w29_adapter_91f75f_p1` | `plugins/platforms/dingtalk/adapter.py` | `69330b0988` | 2026-11-28 | `hermes-labs-plugins` repo, subdir `dingtalk` |
| `w29_adapter_91f75f_p2` | `plugins/platforms/dingtalk/adapter.py` | `69330b0988` | 2026-11-28 | `hermes-labs-plugins` repo, subdir `dingtalk` |

The catalog is what makes these destinations checkable rather than assumed: `plugin-catalog/feishu.yaml`,
`weixin.yaml`, `qqbot.yaml`, `google-meet.yaml` and `teams-pipeline.yaml` all point at
`https://github.com/NousResearch/hermes-official-plugins` (subdir = the plugin name), while `wecom.yaml` and
`dingtalk.yaml` point at `https://github.com/NousResearch/hermes-labs-plugins`. Feishu's rows above say "Hermes Labs"
only because that is how the earlier sweep worded it; the catalog entry for `feishu` is `hermes-official-plugins`.

Dates re-derived while writing this section disagree with the earlier rows: `cad3ea20c7` and `fdba7e748c` are both
**2026-11-24** by `git log --diff-filter=D -1 --date=short`, not 2026-11-28. The `?` commits in the table above are
`cad3ea20c7` (feishu) and `1cf261a8cd` (wecom) by the same command; they are left as written because those areas are not
part of this sweep, but the derivation shown here is the one to trust.

### Re-pointed, not quarantined (`tests/`, no fixture change)

Eighteen areas in the same load-audit failure set had a **live** reference and were fixed in place, per the first rule
of `docs/dev/reference-moved.md:54-57`: the mapping belongs in `tests/quarry_paths.py`, so one table row repairs every
oracle that opens the old path.

- `RENAMES` gained or corrected: `tools/transcription_common.py` → `speech/transcription/settings.py` (the package
  `__init__` is a docstring, so the old row resolved to a file with none of the names — this alone made every STT oracle
  report a clean empty verdict), `tools/transcription_chunking.py`, `tools/transcription_whisper_cpp.py`,
  `tools/delegate_tool_prefix_gate.py`, `tools/async_delegation_recovery_hints.py`,
  `tools/async_delegation_worker.py` (was pointing at `background.py`, wrong file),
  `tools/process_registry_notifications.py` → `agent/completion_notices/rendering.py` (was pointing at
  `hermes_cli/cli_process_notifications.py`, which does not define `async_delegation_display_text`),
  `tools/browser_session_real_profile.py`, `tools/bot_desktop/browser.py`.
- Oracles whose *import* (not path) named the old module were re-pointed: `agent.subagents.{continuation,recovery_hints,
  prefix_gate,config,registry}`, `speech.transcription.whisper_cpp`, `browser.{desktop_profile,session_real_profile}`,
  `tools.mcp.schema`, `agent.completion_notices.rendering`.
- `transcription_flow` also needed its seam stub registered under the new name
  (`sys.modules["speech.voice_mode_transcript"]`): `chunking.py` imports `is_whisper_hallucination` by its post-move
  name, so the stub was bypassed and seven cases lost a trace event. With that row the gate reports **170 cases,
  0 mismatches** — it had been a green-looking empty verdict before.
- `w19_client_ead47a` was not a rename at all: the two predicates now live in `agent/gemini_model_family.py` and
  `agent/reasoning_effort.py`, and `plugins/model-providers/google/native_adapter.py` only re-imports
  `gemini_version as _gemini_version`, so the oracle extracts from the defs rather than from an alias.

Two re-pointed areas now load and measure but stay `RED`, and neither redness is about the quarantine class:

- `ws_revive1` — 151 cases, 9 mismatches: case 26 (`ws_u_profile_platform_ports`) still emits `feishu`/`wecom_callback`
  because the C harness pins a table upstream pruned in `cad3ea20c7`/`1cf261a8cd` (the same removals as this table); the
  other eight are `_discover_dashboard_plugins`, where upstream added `_spellings`/`_owned`/`_stamp` and the
  `_PluginNameOwners` class after the fixture was baked. Both are port debt, not measurement holes. Its pin guard was
  narrowed to the post-removal table so the drift shows up per case instead of hiding behind a fatal load.
- `tail_revive3` — 361 cases, 29 mismatches, all `in_excluded_root_dir`: the extraction is missing
  `HOST_MANAGED_ROOT_DIRS`, a constant `hermes_cli/home_data_layout.py` gained after the fixture was baked, so the
  recorded C answer is the old `NameError`. Unrelated to any move; left visible rather than papered over.

### What the eighteen now measure

Run with each area's own fixture (`python tests/oracle_<area>.py < tests/fixtures/<area>.jsonl`, `PYTHONPATH` unset —
inheriting the agent payload's `PYTHONPATH` shadows the quarry and produces fake `ModuleNotFoundError`s):

| area | cases | mismatches |
|---|---|---|
| `w16_delegateto_f07f8d` | 25 | 0 |
| `w16_transcripti_8d219c` | 25 | 0 |
| `w17_asyncdeleg_c94879` | 16 | 0 |
| `w17_browserses_dec4eb` | 19 | 0 |
| `w17_delegateto_5314c5` | 28 | 0 |
| `w18_delegateto_d76c3e` | 20 | 0 |
| `w18_transcripti_9f815d` | 15 | 0 |
| `w19_client_ead47a` | 36 | 0 |
| `w25_browserpre_4511a0` | 21 | 0 |
| `w25_asyncdeleg_9f3438` | 34 | 0 |
| `w25_delegateto_a1fd91` | 36 | 0 |
| `w25_transcript_064b5f` | 21 | 0 |
| `w26_pluginsact_d4fbe5` | 17 | 0 |
| `w29_sessionnot_c045cd_p2` | 38 | 0 |
| `w30_runtime_3588a2_p2` | 74 | 0 |
| `transcription_flow` | 170 | 0 |
| `ws_revive1` | 151 | 9 |
| `tail_revive3` | 361 | 29 |

Their `.testbin/expected/<area>.expected` files are *pre-fix* verdicts, so the census still badges sixteen of them
`RED` until the next grading pass re-bakes the harness; the numbers above are what the oracles actually answer today.
Hand-writing a verdict to flip a badge would be the same lie as the empty `0 cases` greens, so the badges are left to
the grader.
| `conversation_compression` | never had a fixture — the oracle existed with no cases to feed it | n/a | 2026-12-01 | nothing to measure: kept as the record of the intended coverage |
| `conversation_compression_flow` | same | n/a | 2026-12-01 | same |

