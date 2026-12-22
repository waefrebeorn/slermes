/*
 * shared_metrics_drift.c -- real C11 port of the packaging-time conformance of
 * rows an earlier build stored of upstream Slermes
 *   slermes_cli/observability/shared_metrics_drift.py.
 *
 * PoP: w21_sharedmetr_b6c0a5_shape_known @ slermes_cli/observability/shared_metrics_drift.py:counter_dimensions_shape_is_known
 * PoP: w21_sharedmetr_b6c0a5_conform @ slermes_cli/observability/shared_metrics_drift.py:conform_counter_dimensions
 * PoP: w21_sharedmetr_b6c0a5_metric_identifier @ slermes_cli/observability/shared_metrics_contract.py:_metric_identifier
 *
 * The module itself is pure; everything it reads is the shared-metrics product
 * contract (_METRIC_FIELDS, _LEGACY_METRIC_FIELDS, _COUNTER_DIMENSION_VALUES,
 * _IDENTIFIER_FIELDS, _metric_identifier). Those closed tables are mirrored
 * below verbatim from the live contract, generated -- not transcribed -- by
 * tests/emit_shared_metrics_contract.py (rewrite) / --check (exit 1 when the
 * contract moved), so a contract edit upstream shows up as an oracle mismatch
 * rather than as silent drift.
 *
 * Catalog-backed enums (a _CatalogValues, filled from the installed plugin
 * catalog at run time) are the module's one data seam: the caller passes the
 * catalog snapshot it packaged with, exactly as _CatalogValues.values() would.
 */

#include "slermes_json.h"
#include "noc_w21_sharedmetr_b6c0a5.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- BEGIN GENERATED: shared-metrics contract tables (tests/emit_shared_metrics_contract.py) --- */
typedef struct { const char *metric; const char *const *fields; } smd_field_set;
typedef struct { const char *metric; const char *field; const char *const *values; } smd_enum_entry;
typedef struct { const char *metric; const char *field; int max_length; } smd_ident_entry;
typedef struct { const char *metric; const char *field; } smd_field_pair;

/* metric -> closed dimension field set (fields + identifier fields) */
static const char *const SMD_MF_0[] = {"cause", "model", "provider", NULL};
static const char *const SMD_MF_1[] = {NULL};
static const char *const SMD_MF_2[] = {"context_fill_bucket", "failure_class", "outcome", "trigger", NULL};
static const char *const SMD_MF_3[] = {"described_first", "outcome", "searches_before_bucket", NULL};
static const char *const SMD_MF_4[] = {"limit_hit", "model", "peak_fill_bucket", "provider", "window_bucket", NULL};
static const char *const SMD_MF_5[] = {"delivery_kind", "duration_bucket", "outcome", NULL};
static const char *const SMD_MF_6[] = {"archived_bucket", "created_bucket", "merged_bucket", "outcome", "patched_bucket", "trigger", NULL};
static const char *const SMD_MF_7[] = {"depth", "mode", "outcome", "subagent_count_bucket", NULL};
static const char *const SMD_MF_8[] = {"action", "count_bucket", "via", NULL};
static const char *const SMD_MF_9[] = {"direction", "setting", "signal", "target", NULL};
static const char *const SMD_MF_10[] = {"area", NULL};
static const char *const SMD_MF_11[] = {"detail", "kind", NULL};
static const char *const SMD_MF_12[] = {"frame_bucket", "visible_minutes_bucket", NULL};
static const char *const SMD_MF_13[] = {"active_minutes_bucket", "bot_count_bucket", "messages_sent_bucket", "mode", NULL};
static const char *const SMD_MF_14[] = {"event", "step", NULL};
static const char *const SMD_MF_15[] = {"active_minutes_bucket", "active_profile_count_bucket", "gateway_peak_busy_chats_bucket", "primary_model", "primary_provider", "surfaces_used_count", NULL};
static const char *const SMD_MF_16[] = {"active_minutes_bucket", "surface", NULL};
static const char *const SMD_MF_17[] = {"backend", "error_class", "kind", "outcome", NULL};
static const char *const SMD_MF_18[] = {"failure_class", "kind", "name", "outcome", "registry", "source", NULL};
static const char *const SMD_MF_19[] = {"error_class", "from_provider", "to_provider", NULL};
static const char *const SMD_MF_20[] = {"days_since_install_bucket", "feature", NULL};
static const char *const SMD_MF_21[] = {"event", "kind", "name", "surface", NULL};
static const char *const SMD_MF_22[] = {"match_strategy", "mode", "outcome", "tool", NULL};
static const char *const SMD_MF_23[] = {"disposition", "platform", "wait_bucket", NULL};
static const char *const SMD_MF_24[] = {"first_response_bucket", "platform", NULL};
static const char *const SMD_MF_25[] = {"install_age_bucket", "milestone", NULL};
static const char *const SMD_MF_26[] = {"duration_bucket", "failed_stage", "failure_class", "installer", "outcome", NULL};
static const char *const SMD_MF_27[] = {"behind_bucket", "compression_prepare_ahead", "cron_job_count_bucket", "display_language", "gpu_class", "group_chat_active_7d_count_bucket", "group_chat_count_bucket", "group_chat_created_7d_count_bucket", "group_chat_peer_count_bucket", "hosting", "install_age_bucket", "local_model_provider_used", "main_provider", "mcp_server_count_bucket", "memory_provider", "messaging_platform_count_bucket", "plugin_count_bucket", "profile_count_bucket", "ram_bucket", "release_channel", "skill_count_bucket", "terminal_backend", "version_age_bucket", NULL};
static const char *const SMD_MF_28[] = {"detector", "model", "provider", "signal", NULL};
static const char *const SMD_MF_29[] = {"failure_class", "op", "origin", "outcome", "provider", NULL};
static const char *const SMD_MF_30[] = {"call_role", "locality", "model_family", "outcome", "provider_family", NULL};
static const char *const SMD_MF_31[] = {"model", "provider", "signal", NULL};
static const char *const SMD_MF_32[] = {"issue", "model", "provider", NULL};
static const char *const SMD_MF_33[] = {"call_role", "error_class", "model", "outcome", "provider", "ttft_bucket", NULL};
static const char *const SMD_MF_34[] = {"execution_surface", "from_provider", "to_provider", NULL};
static const char *const SMD_MF_35[] = {"model", "provider", "turns_before_switch_bucket", NULL};
static const char *const SMD_MF_36[] = {"aux_task", "call_role", "model", "provider", "token_type", NULL};
static const char *const SMD_MF_37[] = {"call_role", "issue", "model", "provider", NULL};
static const char *const SMD_MF_38[] = {"failure_class", "outcome", "platform", NULL};
static const char *const SMD_MF_39[] = {"error_class", "event", "platform", NULL};
static const char *const SMD_MF_40[] = {"event", "failure_class", "origin", "reason", "wait_bucket", NULL};
static const char *const SMD_MF_41[] = {"crash_class", "exit_kind", "process_kind", NULL};
static const char *const SMD_MF_42[] = {"event", "failure_class", "provider", "surface", NULL};
static const char *const SMD_MF_43[] = {"active_duration_bucket", "entrypoint", "execution_surface", "failed_turn_count_bucket", "last_outcome", "message_count_bucket", "model_call_count_bucket", "platform", "tool_call_count_bucket", "turn_count_bucket", NULL};
static const char *const SMD_MF_44[] = {"provider", "surface", NULL};
static const char *const SMD_MF_45[] = {"action", "provenance", NULL};
static const char *const SMD_MF_46[] = {"post_patch_state", "provenance", "reuse_state", "skill_name", "use_count_bucket", NULL};
static const char *const SMD_MF_47[] = {"command", "execution_surface", NULL};
static const char *const SMD_MF_48[] = {"latency_bucket", "surface", NULL};
static const char *const SMD_MF_49[] = {"api_calls_bucket", "model", "outcome", "provider", "tokens_bucket", "tool_calls_bucket", NULL};
static const char *const SMD_MF_50[] = {"duration_bucket", "execution_surface", "outcome", "retry_count_bucket", NULL};
static const char *const SMD_MF_51[] = {"end_reason", "entrypoint", "execution_surface", "failure_class", "outcome", "platform", "termination", NULL};
static const char *const SMD_MF_52[] = {"entrypoint", "execution_surface", "platform", NULL};
static const char *const SMD_MF_53[] = {"backend", "command_kind", "outcome", NULL};
static const char *const SMD_MF_54[] = {"error_class", "outcome", "tool_name", NULL};
static const char *const SMD_MF_55[] = {"attribution", "outcome", NULL};
static const char *const SMD_MF_56[] = {"connector_share", "model", "provider", "size_bucket", NULL};
static const char *const SMD_MF_57[] = {"approval_outcome", "outcome", "tool_category", NULL};
static const char *const SMD_MF_58[] = {"latency_bucket", "retry_count_bucket", "tool_category", NULL};
static const char *const SMD_MF_59[] = {"toolset", "used", NULL};
static const char *const SMD_MF_60[] = {"original_size_bucket", "tool", "truncated", NULL};
static const char *const SMD_MF_61[] = {"enabled_tool_count_bucket", "execution_surface", "tool_schema_tokens_bucket", NULL};
static const char *const SMD_MF_62[] = {"model", "next_outcome", "next_tool", "provider", "tool", NULL};
static const char *const SMD_MF_63[] = {"hits_bucket", "outcome", "scope", NULL};
static const char *const SMD_MF_64[] = {"model", "provider", "tool_name", NULL};
static const char *const SMD_MF_65[] = {"apply_mode", "duration_bucket", "failed_stage", "failure_class", "from_version_age_bucket", "kind", "outcome", NULL};
static const char *const SMD_MF_66[] = {"duration_bucket", "outcome", "stage", NULL};
static const char *const SMD_MF_67[] = {"model", "provider", "reason", "tokens_bucket", NULL};

static const smd_field_set METRIC_FIELDS[] = {
    {"slermes.cache_break.count", SMD_MF_0},
    {"slermes.client.active", SMD_MF_1},
    {"slermes.compression.count", SMD_MF_2},
    {"slermes.connector_chain.count", SMD_MF_3},
    {"slermes.context_peak.count", SMD_MF_4},
    {"slermes.cron.run", SMD_MF_5},
    {"slermes.curator.run.count", SMD_MF_6},
    {"slermes.delegation.run.count", SMD_MF_7},
    {"slermes.desktop.action_use", SMD_MF_8},
    {"slermes.desktop.dislike", SMD_MF_9},
    {"slermes.desktop.feature_use", SMD_MF_10},
    {"slermes.desktop.friction", SMD_MF_11},
    {"slermes.desktop.long_frames.sum", SMD_MF_12},
    {"slermes.desktop.mode_use", SMD_MF_13},
    {"slermes.desktop.onboarding", SMD_MF_14},
    {"slermes.engagement.day.count", SMD_MF_15},
    {"slermes.engagement.surface_day.count", SMD_MF_16},
    {"slermes.execution_backend.count", SMD_MF_17},
    {"slermes.extension.install.count", SMD_MF_18},
    {"slermes.fallback.count", SMD_MF_19},
    {"slermes.feature_adoption.count", SMD_MF_20},
    {"slermes.feature_disabled.count", SMD_MF_21},
    {"slermes.file_edit.count", SMD_MF_22},
    {"slermes.gateway.busy_arrival.count", SMD_MF_23},
    {"slermes.gateway.reply_latency", SMD_MF_24},
    {"slermes.install.milestone", SMD_MF_25},
    {"slermes.install.run", SMD_MF_26},
    {"slermes.install.snapshot", SMD_MF_27},
    {"slermes.loop_guard.count", SMD_MF_28},
    {"slermes.memory.op.count", SMD_MF_29},
    {"slermes.model_call.count", SMD_MF_30},
    {"slermes.model_friction.count", SMD_MF_31},
    {"slermes.model_reply_issue.count", SMD_MF_32},
    {"slermes.model_route.count", SMD_MF_33},
    {"slermes.model_switch.count", SMD_MF_34},
    {"slermes.model_switch_after.count", SMD_MF_35},
    {"slermes.model_tokens.sum", SMD_MF_36},
    {"slermes.model_tool_quality.count", SMD_MF_37},
    {"slermes.platform.delivery", SMD_MF_38},
    {"slermes.platform.health", SMD_MF_39},
    {"slermes.prepared_compaction.count", SMD_MF_40},
    {"slermes.process.exit", SMD_MF_41},
    {"slermes.provider_setup.count", SMD_MF_42},
    {"slermes.session.count", SMD_MF_43},
    {"slermes.setup.completed", SMD_MF_44},
    {"slermes.skill.lifecycle.count", SMD_MF_45},
    {"slermes.skill.load.count", SMD_MF_46},
    {"slermes.slash_command.count", SMD_MF_47},
    {"slermes.startup.latency", SMD_MF_48},
    {"slermes.task_cost.count", SMD_MF_49},
    {"slermes.task_run.duration", SMD_MF_50},
    {"slermes.task_run.finished", SMD_MF_51},
    {"slermes.task_run.started", SMD_MF_52},
    {"slermes.terminal.outcome.count", SMD_MF_53},
    {"slermes.tool.usage.count", SMD_MF_54},
    {"slermes.tool_approval.count", SMD_MF_55},
    {"slermes.tool_batch.count", SMD_MF_56},
    {"slermes.tool_call.count", SMD_MF_57},
    {"slermes.tool_call.latency", SMD_MF_58},
    {"slermes.tool_enabled_unused.count", SMD_MF_59},
    {"slermes.tool_output_truncation.count", SMD_MF_60},
    {"slermes.tool_overhead.count", SMD_MF_61},
    {"slermes.tool_recovery.count", SMD_MF_62},
    {"slermes.tool_search.count", SMD_MF_63},
    {"slermes.tool_unavailable.count", SMD_MF_64},
    {"slermes.update.run", SMD_MF_65},
    {"slermes.update.stage", SMD_MF_66},
    {"slermes.wasted_tokens.count", SMD_MF_67},
    {NULL, NULL}
};

/* Older field sets still accepted at packaging, one row per drained shape. */
static const char *const SMD_LG_0[] = {"context_fill_bucket", "outcome", "trigger", NULL};
static const char *const SMD_LG_1[] = {"active_minutes_bucket", "active_profile_count_bucket", "primary_model", "primary_provider", "surfaces_used_count", NULL};
static const char *const SMD_LG_2[] = {"kind", "name", "outcome", "source", NULL};
static const char *const SMD_LG_3[] = {"cron_job_count_bucket", "mcp_server_count_bucket", "memory_provider", "plugin_count_bucket", "profile_count_bucket", "skill_count_bucket", NULL};
static const char *const SMD_LG_4[] = {"cron_job_count_bucket", "display_language", "install_age_bucket", "main_provider", "mcp_server_count_bucket", "memory_provider", "messaging_platform_count_bucket", "plugin_count_bucket", "profile_count_bucket", "skill_count_bucket", "terminal_backend", NULL};
static const char *const SMD_LG_5[] = {"behind_bucket", "cron_job_count_bucket", "display_language", "gpu_class", "install_age_bucket", "local_model_provider_used", "main_provider", "mcp_server_count_bucket", "memory_provider", "messaging_platform_count_bucket", "plugin_count_bucket", "profile_count_bucket", "ram_bucket", "release_channel", "skill_count_bucket", "terminal_backend", "version_age_bucket", NULL};
static const char *const SMD_LG_6[] = {"behind_bucket", "compression_prepare_ahead", "cron_job_count_bucket", "display_language", "gpu_class", "install_age_bucket", "local_model_provider_used", "main_provider", "mcp_server_count_bucket", "memory_provider", "messaging_platform_count_bucket", "plugin_count_bucket", "profile_count_bucket", "ram_bucket", "release_channel", "skill_count_bucket", "terminal_backend", "version_age_bucket", NULL};
static const char *const SMD_LG_7[] = {"behind_bucket", "compression_prepare_ahead", "cron_job_count_bucket", "display_language", "gpu_class", "hosting", "install_age_bucket", "local_model_provider_used", "main_provider", "mcp_server_count_bucket", "memory_provider", "messaging_platform_count_bucket", "plugin_count_bucket", "profile_count_bucket", "ram_bucket", "release_channel", "skill_count_bucket", "terminal_backend", "version_age_bucket", NULL};
static const char *const SMD_LG_8[] = {"op", "origin", "outcome", "provider", NULL};
static const char *const SMD_LG_9[] = {"model", "provider", NULL};
static const char *const SMD_LG_10[] = {"call_role", "error_class", "model", "outcome", "provider", NULL};
static const char *const SMD_LG_11[] = {"active_duration_bucket", "entrypoint", "execution_surface", "failed_turn_count_bucket", "last_outcome", "platform", "turn_count_bucket", NULL};
static const char *const SMD_LG_12[] = {"post_patch_state", "provenance", "reuse_state", "use_count_bucket", NULL};
static const char *const SMD_LG_13[] = {"duration_bucket", "end_reason", "entrypoint", "execution_surface", "model_call_count_bucket", "outcome", "retry_count_bucket", "termination", "tool_call_count_bucket", NULL};
static const char *const SMD_LG_14[] = {"entrypoint", "execution_surface", NULL};
static const char *const SMD_LG_15[] = {"approval_outcome", "latency_bucket", "outcome", "retry_count_bucket", "tool_category", NULL};
static const char *const SMD_LG_16[] = {"apply_mode", "duration_bucket", "failed_stage", "from_version_age_bucket", "kind", "outcome", NULL};

static const smd_field_set LEGACY_SETS[] = {
    {"slermes.compression.count", SMD_LG_0},
    {"slermes.engagement.day.count", SMD_LG_1},
    {"slermes.extension.install.count", SMD_LG_2},
    {"slermes.install.snapshot", SMD_LG_3},
    {"slermes.install.snapshot", SMD_LG_4},
    {"slermes.install.snapshot", SMD_LG_5},
    {"slermes.install.snapshot", SMD_LG_6},
    {"slermes.install.snapshot", SMD_LG_7},
    {"slermes.memory.op.count", SMD_LG_8},
    {"slermes.model_route.count", SMD_LG_9},
    {"slermes.model_route.count", SMD_LG_10},
    {"slermes.session.count", SMD_LG_11},
    {"slermes.skill.load.count", SMD_LG_12},
    {"slermes.task_run.finished", SMD_LG_13},
    {"slermes.task_run.started", SMD_LG_14},
    {"slermes.tool_call.count", SMD_LG_15},
    {"slermes.update.run", SMD_LG_16},
    {NULL, NULL}
};

/* Closed enum sets. Catalog-backed fields are absent here on purpose: they
 * travel in the caller's catalog snapshot. */
static const char *const SMD_EN_0[] = {"cache_expired", "compression", "model_switch", "provider_reported_miss", "system_prompt_rebuild", "toolset_change", NULL};
static const char *const SMD_EN_1[] = {"50_to_75", "75_to_90", "90_to_100", "gte_100", "lt_50", "unknown", NULL};
static const char *const SMD_EN_2[] = {"attempt_superseded", "aux_model_fallback", "commit_fence_cancelled", "empty_post_handoff_window", "empty_transcript", "exception", "explicit_interrupt", "feasibility_skip", "insufficient_messages", "lock_contended", "no_compressible_window", "no_progress", "none", "other", "pool_saturated", "rollback", "session_split_failed", "snapshot_stale", "stall_deterministic_fallback", "stall_interrupted", "summary_auth_failure", "summary_empty_content_failure", "summary_generation_aborted", "summary_generation_failed", "summary_network_failure", "summary_overload_degraded", "summary_overload_failure", "summary_truncated_failure", "unknown", "would_grow", NULL};
static const char *const SMD_EN_3[] = {"failed", "skipped", "success", NULL};
static const char *const SMD_EN_4[] = {"auto", "manual", "other", "overflow", NULL};
static const char *const SMD_EN_5[] = {"no", "yes", NULL};
static const char *const SMD_EN_6[] = {"blocked", "cancelled", "failed", "success", "timed_out", "unknown", NULL};
static const char *const SMD_EN_7[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_8[] = {"no", "yes", NULL};
static const char *const SMD_EN_9[] = {"50_to_75", "75_to_90", "90_to_100", "gte_100", "lt_50", "unknown", NULL};
static const char *const SMD_EN_10[] = {"128k_to_256k", "256k_to_1m", "32k_to_128k", "gte_1m", "lt_32k", "unknown", NULL};
static const char *const SMD_EN_11[] = {"local", "none", "other", "platform", "webhook", NULL};
static const char *const SMD_EN_12[] = {"1s_to_5s", "2m_to_10m", "30s_to_2m", "5s_to_30s", "gte_10m", "lt_1s", NULL};
static const char *const SMD_EN_13[] = {"cancelled", "failed", "missed", "skipped", "success", NULL};
static const char *const SMD_EN_14[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_15[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_16[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_17[] = {"failed", "skipped", "success", NULL};
static const char *const SMD_EN_18[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_19[] = {"manual", "scheduled", NULL};
static const char *const SMD_EN_20[] = {"1", "2", "3", "gte_4", NULL};
static const char *const SMD_EN_21[] = {"background", "foreground", NULL};
static const char *const SMD_EN_22[] = {"cancelled", "failed", "partial", "success", NULL};
static const char *const SMD_EN_23[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_24[] = {"appearance.toggleMode", "composer.attach", "composer.cancel", "composer.dictate", "composer.focus", "composer.help", "composer.history", "composer.mention", "composer.modelPicker", "composer.newline", "composer.queue", "composer.reasoningDown", "composer.reasoningUp", "composer.send", "composer.sendQueued", "composer.slash", "composer.steer", "composer.voice", "conversation.scrollPageDown", "conversation.scrollPageUp", "hud.snapToPointer", "keybinds.openPanel", "message.copy", "message.retry", "nav.agents", "nav.artifacts", "nav.capabilities", "nav.commandCenter", "nav.commandPalette", "nav.cron", "nav.messaging", "nav.profiles", "nav.settings", "other", "profile.create", "profile.default", "profile.next", "profile.prev", "profile.toggleAll", "session.archive", "session.focusSearch", "session.new", "session.newTab", "session.newWindow", "session.next", "session.prev", "session.togglePin", "view.closeTab", "view.closeTerminal", "view.cycleSidebarGrouping", "view.findInPage", "view.findNext", "view.findPrevious", "view.flipPanes", "view.newTerminal", "view.nextTerminal", "view.prevTerminal", "view.reopenTab", "view.selectionToComposer", "view.showBrowser", "view.showFiles", "view.showTerminal", "view.terminalCopy", "view.terminalPaste", "view.toggleHud", "view.toggleProfileRail", "view.toggleReview", "view.toggleRightSidebar", "view.toggleSidebar", "view.toggleSimpleMode", "view.toggleStatusbar", "view.toggleTabStrip", "workspace.newWorktree", "workspace.openFolder", NULL};
static const char *const SMD_EN_25[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_26[] = {"click", "menu", "palette", "shortcut", NULL};
static const char *const SMD_EN_27[] = {"away_from_default", "none", "to_default", NULL};
static const char *const SMD_EN_28[] = {"cancelled", "feature_disabled", "quick_close", "rage_click", "setting_off_default", "undo", NULL};
static const char *const SMD_EN_29[] = {"agents", "appearance.toggleMode", "artifacts", "backdrop", "bot_activity_toasts", "bot_mode", "browser_pane", "capabilities", "closed_tab", "command_center", "command_palette", "composer.attach", "composer.cancel", "composer.dictate", "composer.focus", "composer.help", "composer.history", "composer.mention", "composer.modelPicker", "composer.newline", "composer.queue", "composer.reasoningDown", "composer.reasoningUp", "composer.send", "composer.sendQueued", "composer.slash", "composer.steer", "composer.voice", "composer_popout_gestures", "conversation.scrollPageDown", "conversation.scrollPageUp", "cron", "extension_page", "file_pane", "find_in_page", "free_tier_sign_in", "hud.snapToPointer", "intro_splash", "kanban", "keybind_capture", "keybinds.openPanel", "message.copy", "message.retry", "messaging", "model_picker", "native_notifications", "nav.agents", "nav.artifacts", "nav.capabilities", "nav.commandCenter", "nav.commandPalette", "nav.cron", "nav.messaging", "nav.profiles", "nav.settings", "notification_kind", "other", "profile.create", "profile.default", "profile.next", "profile.prev", "profile.toggleAll", "profiles", "project_create", "projects", "provider_oauth", "reactions", "restored_draft", "review_pane", "session.archive", "session.focusSearch", "session.new", "session.newTab", "session.newWindow", "session.next", "session.prev", "session.togglePin", "session_import", "session_picker", "session_search", "session_switcher", "setting", "settings_about", "settings_billing", "settings_config_advanced", "settings_config_appearance", "settings_config_browser", "settings_config_chat", "settings_config_memory", "settings_config_model", "settings_config_safety", "settings_config_voice", "settings_config_workspace", "settings_gateway", "settings_keybinds", "settings_keys", "settings_notifications", "settings_other", "settings_providers", "settings_sessions", "settings_vault", "skins", "starmap", "terminal_pane", "thread_timeline", "tips", "tours", "vibe_hearts", "view.closeTab", "view.closeTerminal", "view.cycleSidebarGrouping", "view.findInPage", "view.findNext", "view.findPrevious", "view.flipPanes", "view.newTerminal", "view.nextTerminal", "view.prevTerminal", "view.reopenTab", "view.selectionToComposer", "view.showBrowser", "view.showFiles", "view.showTerminal", "view.terminalCopy", "view.terminalPaste", "view.toggleHud", "view.toggleProfileRail", "view.toggleReview", "view.toggleRightSidebar", "view.toggleSidebar", "view.toggleSimpleMode", "view.toggleStatusbar", "view.toggleTabStrip", "voice_conversation", "voice_dictation", "webhooks", "workspace.newWorktree", "workspace.openFolder", NULL};
static const char *const SMD_EN_30[] = {"agents", "artifacts", "bot_mode", "browser_pane", "capabilities", "command_center", "command_palette", "cron", "extension_page", "file_pane", "find_in_page", "kanban", "messaging", "model_picker", "other", "profiles", "projects", "review_pane", "session_import", "session_picker", "session_search", "session_switcher", "settings_about", "settings_billing", "settings_config_advanced", "settings_config_appearance", "settings_config_browser", "settings_config_chat", "settings_config_memory", "settings_config_model", "settings_config_safety", "settings_config_voice", "settings_config_workspace", "settings_gateway", "settings_keybinds", "settings_keys", "settings_notifications", "settings_other", "settings_providers", "settings_sessions", "settings_vault", "skins", "starmap", "terminal_pane", "voice_conversation", "voice_dictation", "webhooks", NULL};
static const char *const SMD_EN_31[] = {"100ms_to_250ms", "1s_to_5s", "250ms_to_1s", "api_key_missing", "api_key_rejected", "artifacts_partial_load", "backend_exit", "backend_skew", "background_queue_stuck", "billing_banner", "billing_block", "build_discontinued", "client_behind", "composer_queue_stuck", "crash", "credits", "disk_full", "free_tier_notice", "gateway_auth_failed", "gateway_error", "gte_5s", "gui_skew", "install_method", "killed", "mcp_health", "method_not_allowed", "microphone_permission", "model_warning", "network", "onboarding_handoff", "oom", "other", "pool_slot_timeout", "restart_required", "restored_draft", "rpc_out_of_sync", "runtime_not_ready", "session_compress", "storage_failure", "terminal_backend", "timeout", "tip", "unclassified", "update_available", "voice_live_unavailable", "voice_stop_hint", NULL};
static const char *const SMD_EN_32[] = {"backend_disconnect", "error_toast", "notice_dismissed", "renderer_crash", "slow_frame", NULL};
static const char *const SMD_EN_33[] = {"100ms_to_250ms", "1s_to_5s", "250ms_to_1s", "50ms_to_100ms", "gte_5s", "none", NULL};
static const char *const SMD_EN_34[] = {"0", "2h_to_6h", "30m_to_2h", "5m_to_30m", "gte_6h", "lt_5m", NULL};
static const char *const SMD_EN_35[] = {"0", "2h_to_6h", "30m_to_2h", "5m_to_30m", "gte_6h", "lt_5m", NULL};
static const char *const SMD_EN_36[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_37[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_38[] = {"bots", "sessions", NULL};
static const char *const SMD_EN_39[] = {"abandoned", "completed", "reached", NULL};
static const char *const SMD_EN_40[] = {"choose_later", "consent", "first_message", "free_tier_ready", "guide", "guide_skip", "model_pick", "provider_api_key", "provider_local", "provider_oauth", "provider_setup", "sign_in", NULL};
static const char *const SMD_EN_41[] = {"0", "2h_to_6h", "30m_to_2h", "5m_to_30m", "gte_6h", "lt_5m", NULL};
static const char *const SMD_EN_42[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_43[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_44[] = {"0", "1", "2", "3", "gte_4", NULL};
static const char *const SMD_EN_45[] = {"0", "2h_to_6h", "30m_to_2h", "5m_to_30m", "gte_6h", "lt_5m", NULL};
static const char *const SMD_EN_46[] = {"acp", "cli", "cron", "desktop", "gateway", "tui", NULL};
static const char *const SMD_EN_47[] = {"browser-use", "browserbase", "camofox", "cdp", "daytona", "docker", "extension", "firecrawl", "lightpanda", "local", "managed_modal", "modal", "other", "remote", "singularity", "ssh", "vercel_sandbox", NULL};
static const char *const SMD_EN_48[] = {"alias", "blocked", "connection_required", "connector_backend", "contract_violation", "exception", "interrupted", "invalid_arguments", "none", "not_allowed", "timeout", "tool_error", "unknown", NULL};
static const char *const SMD_EN_49[] = {"browser", "code", "terminal", NULL};
static const char *const SMD_EN_50[] = {"failed", "success", NULL};
static const char *const SMD_EN_51[] = {"already_installed", "ambiguous", "auth_rejected", "auth_required", "bootstrap_failed", "clone_failed", "config_invalid", "config_rejected", "connect_failed", "deps_declined", "deps_failed", "exception", "fetch_failed", "filesystem_error", "git_missing", "incompatible", "invalid_bundle", "invalid_name", "invalid_source", "manifest_invalid", "missing_credentials", "network", "non_interactive", "none", "not_found", "other", "permission", "rate_limited", "removed_from_catalog", "scan_blocked", "server_start_failed", "stale_index", NULL};
static const char *const SMD_EN_52[] = {"mcp_server", "plugin", "skill", NULL};
static const char *const SMD_EN_53[] = {"failed", "success", NULL};
static const char *const SMD_EN_54[] = {"browse-sh", "clawhub", "github", "slermes-index", "lobehub", "none", "official", "other", "skills-sh", "unresolved", "url", "well-known", NULL};
static const char *const SMD_EN_55[] = {"bundled", "catalog", "hub", "local", "other", "url", NULL};
static const char *const SMD_EN_56[] = {"auth", "auth_permanent", "billing", "content_policy_blocked", "context_overflow", "data_policy_denied", "format_error", "guardrail_blocked", "image_corrupt", "image_too_large", "incomplete_response", "invalid_encrypted_content", "llama_cpp_grammar_pattern", "long_context_tier", "model_entitlement", "model_not_found", "multimodal_tool_content_unsupported", "none", "oauth_long_context_beta_forbidden", "overloaded", "payload_too_large", "provider_policy_blocked", "rate_limit", "reasoning_mandatory", "role_alternation", "server_error", "ssl_cert_verification", "thinking_signature", "timeout", "unknown", "upstream_blocked", "upstream_rate_limit", NULL};
static const char *const SMD_EN_57[] = {"1d_to_7d", "30d_to_90d", "7d_to_30d", "gte_90d", "same_day", "unknown", NULL};
static const char *const SMD_EN_58[] = {"bot_mode", "browser", "cron", "curator", "delegation", "desktop", "gateway_platform", "kanban", "mcp", "memory", "plugins", "projects", "skills_created", "tui", "voice", NULL};
static const char *const SMD_EN_59[] = {"disabled", "re_enabled", NULL};
static const char *const SMD_EN_60[] = {"compression", "curator", "memory", "platform", "plugin", "setting", "skill", "toolset", NULL};
static const char *const SMD_EN_61[] = {"cli_config", "cli_slash", "cli_tools", "dashboard", "desktop", "tui", NULL};
static const char *const SMD_EN_62[] = {"block_anchor", "context_aware", "escape_normalized", "exact", "indentation_flexible", "line_trimmed", "none", "trimmed_boundary", "unicode_normalized", "whitespace_collapsed", "whitespace_normalized", NULL};
static const char *const SMD_EN_63[] = {"replace", "v4a", "whole_file", NULL};
static const char *const SMD_EN_64[] = {"already_applied", "ambiguous", "applied", "failed", "no_match", NULL};
static const char *const SMD_EN_65[] = {"patch", "write_file", NULL};
static const char *const SMD_EN_66[] = {"dropped", "interrupted", "merged", "other", "queued", "steered", NULL};
static const char *const SMD_EN_67[] = {"2m_to_10m", "30s_to_2m", "5s_to_30s", "gte_10m", "lt_5s", "never", NULL};
static const char *const SMD_EN_68[] = {"15s_to_60s", "2s_to_5s", "5s_to_15s", "gte_60s", "lt_2s", NULL};
static const char *const SMD_EN_69[] = {"1d_to_7d", "1h_to_1d", "30d_to_90d", "7d_to_30d", "gte_90d", "lt_1h", "unknown", NULL};
static const char *const SMD_EN_70[] = {"first_delegation", "first_gateway_message", "first_long_session", "first_mcp_tool_success", "first_scheduled_task", "first_skill_created", "first_skill_reused", "first_task_started", "first_task_success", "first_tool_success", "setup_completed", NULL};
static const char *const SMD_EN_71[] = {"2m_to_5m", "30s_to_2m", "5m_to_15m", "gte_15m", "lt_30s", NULL};
static const char *const SMD_EN_72[] = {"complete", "config", "gateway", "none", "other", "prerequisites", "products", "python_deps", "repository", "setup", "venv", NULL};
static const char *const SMD_EN_73[] = {"commit_not_on_branch", "curl_missing", "deps_install_failed", "dir_not_checkout", "download_digest_mismatch", "download_failed", "filesystem_error", "gateway_failed", "git_checkout_failed", "git_clone_failed", "git_extract_failed", "git_fetch_failed", "git_missing", "git_reset_failed", "interrupted", "libstdcxx_missing", "local_changes_blocked", "none", "other", "products_build_failed", "python_install_failed", "setup_failed", "unsupported_platform", "uv_unusable", NULL};
static const char *const SMD_EN_74[] = {"install_ps1", "install_sh", "other", NULL};
static const char *const SMD_EN_75[] = {"failed", "success", NULL};
static const char *const SMD_EN_76[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", "unknown", NULL};
static const char *const SMD_EN_77[] = {"off", "on", NULL};
static const char *const SMD_EN_78[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_79[] = {"amd", "apple_silicon", "intel", "none", "nvidia", "unknown", NULL};
static const char *const SMD_EN_80[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_81[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_82[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_83[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_84[] = {"nous_cloud", "self_hosted", NULL};
static const char *const SMD_EN_85[] = {"1d_to_7d", "1h_to_1d", "30d_to_90d", "7d_to_30d", "gte_90d", "lt_1h", "unknown", NULL};
static const char *const SMD_EN_86[] = {"no", "yes", NULL};
static const char *const SMD_EN_87[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_88[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_89[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_90[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_91[] = {"16g_to_32g", "32g_to_64g", "64g_to_128g", "8g_to_16g", "gte_128g", "lt_8g", "unknown", NULL};
static const char *const SMD_EN_92[] = {"dev", "main", "stable", "unknown", NULL};
static const char *const SMD_EN_93[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_94[] = {"daytona", "docker", "local", "managed_modal", "modal", "other", "singularity", "ssh", "vercel_sandbox", NULL};
static const char *const SMD_EN_95[] = {"30d_to_90d", "7d_to_30d", "gte_90d", "lt_7d", "unknown", NULL};
static const char *const SMD_EN_96[] = {"exact_failure", "idempotent_no_progress", "identical_call_streak", "identical_cycle", "iteration_budget", "same_tool_failure", "subagent_cap", "web_search_cap", NULL};
static const char *const SMD_EN_97[] = {"iteration_cap", "loop_detected", "repeated_tool_call", NULL};
static const char *const SMD_EN_98[] = {"ambiguous", "disabled", "drift", "exception", "gate_refused", "invalid_args", "missing_content", "missing_old_text", "no_match", "none", "other", "over_budget", "provider_error", "read_failed", "retry_cap", "scan_blocked", "staged", "stale_entry", "unknown", "would_empty", NULL};
static const char *const SMD_EN_99[] = {"add", "other", "read", "remove", "replace", "search", NULL};
static const char *const SMD_EN_100[] = {"background_review", "foreground", NULL};
static const char *const SMD_EN_101[] = {"failed", "rejected", "success", NULL};
static const char *const SMD_EN_102[] = {"primary", NULL};
static const char *const SMD_EN_103[] = {"local", "remote", "unknown", NULL};
static const char *const SMD_EN_104[] = {"claude", "deepseek", "gemini", "gemma", "glm", "gpt", "grok", "kimi", "llama", "mimo", "minimax", "mistral", "nemotron", "nova", "o1", "o3", "o4", "qwen", "step", "trinity", "unknown", NULL};
static const char *const SMD_EN_105[] = {"cancelled", "failed", "success", NULL};
static const char *const SMD_EN_106[] = {"aggregator", "custom", "direct", "local", "unknown", NULL};
static const char *const SMD_EN_107[] = {"interrupt", "quick_abandon", "retry", "switch_away", "undo", NULL};
static const char *const SMD_EN_108[] = {"empty", "none", "reasoning_only", "refusal", "truncated_length", NULL};
static const char *const SMD_EN_109[] = {"auxiliary", "primary", NULL};
static const char *const SMD_EN_110[] = {"auth", "auth_permanent", "billing", "content_policy_blocked", "context_overflow", "data_policy_denied", "format_error", "guardrail_blocked", "image_corrupt", "image_too_large", "incomplete_response", "invalid_encrypted_content", "llama_cpp_grammar_pattern", "long_context_tier", "model_entitlement", "model_not_found", "multimodal_tool_content_unsupported", "none", "oauth_long_context_beta_forbidden", "overloaded", "payload_too_large", "provider_policy_blocked", "rate_limit", "reasoning_mandatory", "role_alternation", "server_error", "ssl_cert_verification", "thinking_signature", "timeout", "unknown", "upstream_blocked", "upstream_rate_limit", NULL};
static const char *const SMD_EN_111[] = {"cancelled", "failed", "success", NULL};
static const char *const SMD_EN_112[] = {"1s_to_2s", "2s_to_5s", "500ms_to_1s", "5s_to_15s", "gte_15s", "lt_500ms", "not_streamed", "unknown", NULL};
static const char *const SMD_EN_113[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_114[] = {"1", "11_to_30", "2_to_3", "4_to_10", "gte_31", NULL};
static const char *const SMD_EN_115[] = {"auxiliary", "primary", NULL};
static const char *const SMD_EN_116[] = {"cache_read", "cache_write", "input", "output", "reasoning", NULL};
static const char *const SMD_EN_117[] = {"auxiliary", "primary", NULL};
static const char *const SMD_EN_118[] = {"empty_arguments", "invalid_json", "none", "repaired", "schema_mismatch", "unknown_tool", NULL};
static const char *const SMD_EN_119[] = {"auth", "forbidden", "network", "none", "other", "rate_limited", "too_long", NULL};
static const char *const SMD_EN_120[] = {"failed", "sent", NULL};
static const char *const SMD_EN_121[] = {"auth", "config", "network", "none", "other", "rate_limited", NULL};
static const char *const SMD_EN_122[] = {"connect_failed", "connect_ok", "disconnect", "reconnect", NULL};
static const char *const SMD_EN_123[] = {"auto_disabled", "compaction_failed", "discarded", "internal_error", "pass_cancelled", "pass_completed", "pass_failed", "pass_started", "skipped_busy", "used", NULL};
static const char *const SMD_EN_124[] = {"attempt_superseded", "aux_model_fallback", "commit_fence_cancelled", "empty_post_handoff_window", "empty_transcript", "exception", "explicit_interrupt", "feasibility_skip", "insufficient_messages", "lock_contended", "no_compressible_window", "no_progress", "none", "other", "pool_saturated", "rollback", "session_split_failed", "snapshot_stale", "stall_deterministic_fallback", "stall_interrupted", "summary_auth_failure", "summary_empty_content_failure", "summary_generation_aborted", "summary_generation_failed", "summary_network_failure", "summary_overload_degraded", "summary_overload_failure", "summary_truncated_failure", "unknown", "would_grow", NULL};
static const char *const SMD_EN_125[] = {"none", "tool_batch", "turn_end", NULL};
static const char *const SMD_EN_126[] = {"agent_released", "aux_fallback_main", "compaction_aborted", "fresh_required", "head_moved", "host_cancelled", "none", "other_session", "pass_failed_while_waiting", "provider_context", "rewound", "running_not_fit", "session_boundary", "shape_changed", "superseded", "text_changed", "transcript_shorter", "wait_timeout", NULL};
static const char *const SMD_EN_127[] = {"1s_to_5s", "30s_to_120s", "5s_to_30s", "gte_120s", "lt_1s", "none", NULL};
static const char *const SMD_EN_128[] = {"import_error", "memory_error", "none", "os_error", "other", "runtime_error", NULL};
static const char *const SMD_EN_129[] = {"clean", "crash", "killed", "watchdog", NULL};
static const char *const SMD_EN_130[] = {"cli", "cron", "gateway", "other", "serve", "tui", NULL};
static const char *const SMD_EN_131[] = {"abandoned", "completed", "failed", "started", NULL};
static const char *const SMD_EN_132[] = {"auth", "cancelled", "network", "no_models", "none", "other", NULL};
static const char *const SMD_EN_133[] = {"cli_model", "cli_setup", "dashboard", "desktop", "tui", NULL};
static const char *const SMD_EN_134[] = {"1m_to_5m", "2h_to_8h", "30m_to_2h", "5m_to_30m", "gte_8h", "lt_1m", NULL};
static const char *const SMD_EN_135[] = {"api", "background", "batch", "delegated", "gateway_message", "interactive", "one_shot", "other", "python", "scheduled_task", "unknown", NULL};
static const char *const SMD_EN_136[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_137[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_138[] = {"cancelled", "failed", "success", "timed_out", "unknown", NULL};
static const char *const SMD_EN_139[] = {"0", "1", "101_to_250", "11_to_25", "2", "251_to_1000", "26_to_100", "3_to_5", "6_to_10", "gte_1001", "gte_251", NULL};
static const char *const SMD_EN_140[] = {"0", "1", "101_to_250", "11_to_25", "2", "251_to_1000", "26_to_100", "3_to_5", "6_to_10", "gte_1001", "gte_251", NULL};
static const char *const SMD_EN_141[] = {"0", "1", "101_to_250", "11_to_25", "2", "251_to_1000", "26_to_100", "3_to_5", "6_to_10", "gte_1001", "gte_251", NULL};
static const char *const SMD_EN_142[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_143[] = {"cli", "desktop", "other", NULL};
static const char *const SMD_EN_144[] = {"archived", "created", "edited", "installed", "patched", "restored", "stale", NULL};
static const char *const SMD_EN_145[] = {"agent_created", "external", "installed", "local", "unknown", NULL};
static const char *const SMD_EN_146[] = {"no_new_patch", "not_applicable", "reused_after_patch", NULL};
static const char *const SMD_EN_147[] = {"agent_created", "external", "installed", "local", "unknown", NULL};
static const char *const SMD_EN_148[] = {"first_use", "reused", NULL};
static const char *const SMD_EN_149[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_150[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_151[] = {"1s_to_2s", "2s_to_5s", "500ms_to_1s", "5s_to_10s", "gte_10s", "lt_500ms", NULL};
static const char *const SMD_EN_152[] = {"cli", "desktop_attach", "gateway_boot", "serve_boot", "tui", NULL};
static const char *const SMD_EN_153[] = {"0", "1", "11_to_25", "2", "26_to_50", "3_to_5", "51_to_100", "6_to_10", "gte_101", NULL};
static const char *const SMD_EN_154[] = {"completed", "failed", "interrupted", NULL};
static const char *const SMD_EN_155[] = {"10k_to_50k", "200k_to_1m", "2k_to_10k", "50k_to_200k", "gte_1m", "lt_2k", "unknown", NULL};
static const char *const SMD_EN_156[] = {"0", "1", "11_to_25", "2", "26_to_50", "3_to_5", "51_to_100", "6_to_10", "gte_101", NULL};
static const char *const SMD_EN_157[] = {"1s_to_5s", "2m_to_10m", "30s_to_2m", "5s_to_30s", "gte_10m", "lt_1s", NULL};
static const char *const SMD_EN_158[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_159[] = {"cancelled", "failed", "success", "timed_out", "unknown", NULL};
static const char *const SMD_EN_160[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_161[] = {"1s_to_5s", "2m_to_10m", "30s_to_2m", "5s_to_30s", "gte_10m", "lt_1s", NULL};
static const char *const SMD_EN_162[] = {"approval_denied", "completed", "failed", "guardrail_blocked", "iteration_limit", "system_aborted", "timed_out", "unknown", "user_cancelled", NULL};
static const char *const SMD_EN_163[] = {"api", "background", "batch", "delegated", "gateway_message", "interactive", "one_shot", "other", "python", "scheduled_task", "unknown", NULL};
static const char *const SMD_EN_164[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_165[] = {"auth", "auth_permanent", "billing", "content_policy_blocked", "context_compression", "context_overflow", "data_policy_denied", "empty_response", "exception", "format_error", "guardrail_blocked", "image_corrupt", "image_too_large", "incomplete_response", "invalid_encrypted_content", "llama_cpp_grammar_pattern", "local_error", "long_context_tier", "model_entitlement", "model_not_found", "multimodal_tool_content_unsupported", "none", "oauth_long_context_beta_forbidden", "other", "overloaded", "payload_too_large", "persistence", "provider_policy_blocked", "rate_limit", "reasoning_mandatory", "repeated_errors", "restart_limit", "role_alternation", "server_error", "session_busy", "shutdown", "ssl_cert_verification", "thinking_signature", "timeout", "unknown", "upstream_blocked", "upstream_rate_limit", NULL};
static const char *const SMD_EN_166[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_167[] = {"cancelled", "failed", "success", "timed_out", "unknown", NULL};
static const char *const SMD_EN_168[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_169[] = {"none", "system_aborted", "timed_out", "unknown", "user_cancelled", NULL};
static const char *const SMD_EN_170[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_171[] = {"api", "background", "batch", "delegated", "gateway_message", "interactive", "one_shot", "other", "python", "scheduled_task", "unknown", NULL};
static const char *const SMD_EN_172[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_173[] = {"daytona", "docker", "local", "managed_modal", "modal", "other", "singularity", "ssh", "vercel_sandbox", NULL};
static const char *const SMD_EN_174[] = {"build", "container", "file_ops", "git", "network", "node", "other", "package_manager", "python", "shell", "shell_builtin", "test_runner", NULL};
static const char *const SMD_EN_175[] = {"killed", "nonzero", "ok", "timeout", NULL};
static const char *const SMD_EN_176[] = {"alias", "blocked", "connection_required", "connector_backend", "contract_violation", "exception", "interrupted", "invalid_arguments", "none", "not_allowed", "timeout", "tool_error", "unknown", NULL};
static const char *const SMD_EN_177[] = {"blocked", "cancelled", "failed", "success", "timed_out", "unknown", NULL};
static const char *const SMD_EN_178[] = {"annotate_preview", "browser_back", "browser_cdp", "browser_click", "browser_console", "browser_dialog", "browser_exec", "browser_get_images", "browser_navigate", "browser_press", "browser_scroll", "browser_snapshot", "browser_type", "browser_vault", "browser_vault_enter_code", "browser_vault_fill", "browser_vault_list", "browser_vault_save_login", "browser_vault_unlock", "browser_vision", "clarify", "close_terminal", "computer_use", "connector", "cronjob_manage", "delegate_task", "desktop_preview", "desktop_project", "discord", "discord_admin", "drive_preview", "execute_code", "feishu_doc_read", "feishu_drive_add_comment", "feishu_drive_list_comment_replies", "feishu_drive_list_comments", "feishu_drive_reply_comment", "focus_pane", "gui_tour", "image_generate", "kanban_attach", "kanban_attach_url", "kanban_attachments", "kanban_block", "kanban_comment", "kanban_complete", "kanban_create", "kanban_heartbeat", "kanban_link", "kanban_list", "kanban_request_changes", "kanban_request_review", "kanban_show", "kanban_unblock", "manage_catalog", "manage_connections", "mcp", "memory", "patch", "plugin", "process_manage", "react_to_message", "read_file", "read_terminal", "read_window_below", "search_files", "session_search", "set_theme", "setup_beat", "setup_choose", "show_tip", "skill_manage", "skill_view", "skills_list", "spotify_albums", "spotify_devices", "spotify_library", "spotify_playback", "spotify_playlists", "spotify_queue", "spotify_search", "start_chat", "terminal", "text_to_speech", "todo_list", "tool_call", "tool_describe", "tool_search", "unknown", "video_analyze", "video_generate", "vision_analyze", "web_extract", "web_search", "write_file", "x_search", "xai_video_edit", "xai_video_extend", "yb_query_group_info", "yb_query_group_members", "yb_search_sticker", "yb_send_dm", "yb_send_sticker", NULL};
static const char *const SMD_EN_179[] = {"tool_call", "unattributed", NULL};
static const char *const SMD_EN_180[] = {"approved", "cancelled", "denied", "timed_out", "unknown", NULL};
static const char *const SMD_EN_181[] = {"all", "none", "some", NULL};
static const char *const SMD_EN_182[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_183[] = {"approved", "cancelled", "denied", "not_required", "timed_out", "unknown", NULL};
static const char *const SMD_EN_184[] = {"100ms_to_250ms", "10s_to_30s", "1s_to_2s", "250ms_to_500ms", "2s_to_5s", "500ms_to_1s", "5s_to_10s", "gte_30s", "lt_100ms", "unknown", NULL};
static const char *const SMD_EN_185[] = {"blocked", "cancelled", "failed", "success", "timed_out", "unknown", NULL};
static const char *const SMD_EN_186[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", "unknown", NULL};
static const char *const SMD_EN_187[] = {"browser", "code_execution", "communication", "computer_use", "connector", "delegation", "file", "home_automation", "mcp", "media", "memory", "other", "planning", "project", "scheduler", "skill", "terminal", "unknown", "web", NULL};
static const char *const SMD_EN_188[] = {"100ms_to_250ms", "10s_to_30s", "1s_to_2s", "250ms_to_500ms", "2s_to_5s", "500ms_to_1s", "5s_to_10s", "gte_30s", "lt_100ms", "unknown", NULL};
static const char *const SMD_EN_189[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", "unknown", NULL};
static const char *const SMD_EN_190[] = {"browser", "code_execution", "communication", "computer_use", "connector", "delegation", "file", "home_automation", "mcp", "media", "memory", "other", "planning", "project", "scheduler", "skill", "terminal", "unknown", "web", NULL};
static const char *const SMD_EN_191[] = {"bot_room", "browser", "catalog", "clarify", "code_execution", "coding", "computer_use", "connections", "context_engine", "cronjob", "custom", "debugging", "delegation", "desktop_ui", "discord", "discord_admin", "feishu_doc", "feishu_drive", "file", "slermes-acp", "slermes-api-server", "slermes-bluebubbles", "slermes-cli", "slermes-cron", "slermes-dingtalk", "slermes-discord", "slermes-email", "slermes-feishu", "slermes-gateway", "slermes-matrix", "slermes-mattermost", "slermes-qqbot", "slermes-signal", "slermes-slack", "slermes-sms", "slermes-telegram", "slermes-webhook", "slermes-wecom", "slermes-wecom-callback", "slermes-weixin", "slermes-whatsapp", "slermes-yuanbao", "image_gen", "kanban", "memory", "onboarding", "project", "safe", "search", "session_search", "setup", "skills", "spotify", "start_chat", "terminal", "todo", "tts", "video", "video_gen", "vision", "web", "x_search", "yuanbao", NULL};
static const char *const SMD_EN_192[] = {"no", "yes", NULL};
static const char *const SMD_EN_193[] = {"100k_to_500k", "10k_to_50k", "1k_to_10k", "50k_to_100k", "gte_500k", "lt_1k", "unknown", NULL};
static const char *const SMD_EN_194[] = {"annotate_preview", "browser_back", "browser_cdp", "browser_click", "browser_console", "browser_dialog", "browser_exec", "browser_get_images", "browser_navigate", "browser_press", "browser_scroll", "browser_snapshot", "browser_type", "browser_vault", "browser_vault_enter_code", "browser_vault_fill", "browser_vault_list", "browser_vault_save_login", "browser_vault_unlock", "browser_vision", "clarify", "close_terminal", "computer_use", "connector", "cronjob_manage", "delegate_task", "desktop_preview", "desktop_project", "discord", "discord_admin", "drive_preview", "execute_code", "feishu_doc_read", "feishu_drive_add_comment", "feishu_drive_list_comment_replies", "feishu_drive_list_comments", "feishu_drive_reply_comment", "focus_pane", "gui_tour", "image_generate", "kanban_attach", "kanban_attach_url", "kanban_attachments", "kanban_block", "kanban_comment", "kanban_complete", "kanban_create", "kanban_heartbeat", "kanban_link", "kanban_list", "kanban_request_changes", "kanban_request_review", "kanban_show", "kanban_unblock", "manage_catalog", "manage_connections", "mcp", "memory", "patch", "plugin", "process_manage", "react_to_message", "read_file", "read_terminal", "read_window_below", "search_files", "session_search", "set_theme", "setup_beat", "setup_choose", "show_tip", "skill_manage", "skill_view", "skills_list", "spotify_albums", "spotify_devices", "spotify_library", "spotify_playback", "spotify_playlists", "spotify_queue", "spotify_search", "start_chat", "terminal", "text_to_speech", "todo_list", "tool_call", "tool_describe", "tool_search", "unknown", "video_analyze", "video_generate", "vision_analyze", "web_extract", "web_search", "write_file", "x_search", "xai_video_edit", "xai_video_extend", "yb_query_group_info", "yb_query_group_members", "yb_search_sticker", "yb_send_dm", "yb_send_sticker", NULL};
static const char *const SMD_EN_195[] = {"no", "yes", NULL};
static const char *const SMD_EN_196[] = {"0", "1", "101_to_250", "11_to_25", "2", "26_to_100", "3_to_5", "6_to_10", "gte_251", NULL};
static const char *const SMD_EN_197[] = {"acp", "api", "batch", "cli", "desktop", "gateway", "other", "python", "scheduled_task", "tui", "unknown", NULL};
static const char *const SMD_EN_198[] = {"0", "10k_to_20k", "20k_to_40k", "2k_to_5k", "5k_to_10k", "gte_40k", "lt_2k", NULL};
static const char *const SMD_EN_199[] = {"error", "gave_up", "no_tool_call", "success", NULL};
static const char *const SMD_EN_200[] = {"different", "none", "same", NULL};
static const char *const SMD_EN_201[] = {"annotate_preview", "browser_back", "browser_cdp", "browser_click", "browser_console", "browser_dialog", "browser_exec", "browser_get_images", "browser_navigate", "browser_press", "browser_scroll", "browser_snapshot", "browser_type", "browser_vault", "browser_vault_enter_code", "browser_vault_fill", "browser_vault_list", "browser_vault_save_login", "browser_vault_unlock", "browser_vision", "clarify", "close_terminal", "computer_use", "connector", "cronjob_manage", "delegate_task", "desktop_preview", "desktop_project", "discord", "discord_admin", "drive_preview", "execute_code", "feishu_doc_read", "feishu_drive_add_comment", "feishu_drive_list_comment_replies", "feishu_drive_list_comments", "feishu_drive_reply_comment", "focus_pane", "gui_tour", "image_generate", "kanban_attach", "kanban_attach_url", "kanban_attachments", "kanban_block", "kanban_comment", "kanban_complete", "kanban_create", "kanban_heartbeat", "kanban_link", "kanban_list", "kanban_request_changes", "kanban_request_review", "kanban_show", "kanban_unblock", "manage_catalog", "manage_connections", "mcp", "memory", "patch", "plugin", "process_manage", "react_to_message", "read_file", "read_terminal", "read_window_below", "search_files", "session_search", "set_theme", "setup_beat", "setup_choose", "show_tip", "skill_manage", "skill_view", "skills_list", "spotify_albums", "spotify_devices", "spotify_library", "spotify_playback", "spotify_playlists", "spotify_queue", "spotify_search", "start_chat", "terminal", "text_to_speech", "todo_list", "tool_call", "tool_describe", "tool_search", "unknown", "video_analyze", "video_generate", "vision_analyze", "web_extract", "web_search", "write_file", "x_search", "xai_video_edit", "xai_video_extend", "yb_query_group_info", "yb_query_group_members", "yb_search_sticker", "yb_send_dm", "yb_send_sticker", NULL};
static const char *const SMD_EN_202[] = {"0", "1", "2", "3_to_5", "6_to_10", "gte_11", NULL};
static const char *const SMD_EN_203[] = {"connector_unavailable", "error", "hits", "no_hits", NULL};
static const char *const SMD_EN_204[] = {"both", "connector", "local", NULL};
static const char *const SMD_EN_205[] = {"annotate_preview", "browser_back", "browser_cdp", "browser_click", "browser_console", "browser_dialog", "browser_exec", "browser_get_images", "browser_navigate", "browser_press", "browser_scroll", "browser_snapshot", "browser_type", "browser_vault", "browser_vault_enter_code", "browser_vault_fill", "browser_vault_list", "browser_vault_save_login", "browser_vault_unlock", "browser_vision", "clarify", "close_terminal", "computer_use", "cronjob_manage", "delegate_task", "desktop_preview", "desktop_project", "discord", "discord_admin", "drive_preview", "execute_code", "feishu_doc_read", "feishu_drive_add_comment", "feishu_drive_list_comment_replies", "feishu_drive_list_comments", "feishu_drive_reply_comment", "focus_pane", "gui_tour", "image_generate", "kanban_attach", "kanban_attach_url", "kanban_attachments", "kanban_block", "kanban_comment", "kanban_complete", "kanban_create", "kanban_heartbeat", "kanban_link", "kanban_list", "kanban_request_changes", "kanban_request_review", "kanban_show", "kanban_unblock", "manage_catalog", "manage_connections", "memory", "patch", "process_manage", "react_to_message", "read_file", "read_terminal", "read_window_below", "search_files", "session_search", "set_theme", "setup_beat", "setup_choose", "show_tip", "skill_manage", "skill_view", "skills_list", "spotify_albums", "spotify_devices", "spotify_library", "spotify_playback", "spotify_playlists", "spotify_queue", "spotify_search", "start_chat", "terminal", "text_to_speech", "todo_list", "video_analyze", "video_generate", "vision_analyze", "web_extract", "web_search", "write_file", "x_search", "xai_video_edit", "xai_video_extend", "yb_query_group_info", "yb_query_group_members", "yb_search_sticker", "yb_send_dm", "yb_send_sticker", NULL};
static const char *const SMD_EN_206[] = {"external", "git", "package", "unknown", "zip", NULL};
static const char *const SMD_EN_207[] = {"2m_to_5m", "30s_to_2m", "5m_to_15m", "gte_15m", "lt_30s", NULL};
static const char *const SMD_EN_208[] = {"apply", "build", "deps", "download", "none", "other", "plan", "restart", "snapshot", "verify", NULL};
static const char *const SMD_EN_209[] = {"aborted_before_apply", "branch_missing", "branch_unsupported", "build_failed", "channel_unresolved", "checkout_move_failed", "commit_point_refused", "deps_failed", "detached_head", "disk_full", "downgrade_refused", "download_failed", "exception", "fetch_failed", "fleet_stale", "fleet_unverified", "gateway_pause_failed", "git_failed", "git_in_progress", "git_index_locked", "git_timeout", "head_moved", "interrupted", "local_changes_blocked", "local_changes_parked", "lock_held", "managed_install", "merge_conflict", "none", "not_git_checkout", "old_version_handoff", "os_error", "other", "parked_branch_blocked", "permission_denied", "restart_failed", "stash_restore_rejected", "subprocess_failed", "syntax_rollback", "target_syntax_error", "target_unresolved", "unexpected_branch", "unknown", "venv_foreign_owner", "zip_failed", NULL};
static const char *const SMD_EN_210[] = {"30d_to_90d", "7d_to_30d", "gte_90d", "lt_7d", "unknown", NULL};
static const char *const SMD_EN_211[] = {"cli", "desktop", NULL};
static const char *const SMD_EN_212[] = {"failed", "noop", "partial", "refused", "success", NULL};
static const char *const SMD_EN_213[] = {"2m_to_5m", "30s_to_2m", "5m_to_15m", "gte_15m", "lt_30s", NULL};
static const char *const SMD_EN_214[] = {"failed", "skipped", "success", NULL};
static const char *const SMD_EN_215[] = {"apply", "build", "deps", "plan", "restart", "snapshot", "verify", NULL};
static const char *const SMD_EN_216[] = {"interrupt", "retry", "undo", NULL};
static const char *const SMD_EN_217[] = {"10k_to_50k", "200k_to_1m", "2k_to_10k", "50k_to_200k", "gte_1m", "lt_2k", "unknown", NULL};

static const smd_enum_entry ENUM_VALUES[] = {
    {"slermes.cache_break.count", "cause", SMD_EN_0},
    {"slermes.compression.count", "context_fill_bucket", SMD_EN_1},
    {"slermes.compression.count", "failure_class", SMD_EN_2},
    {"slermes.compression.count", "outcome", SMD_EN_3},
    {"slermes.compression.count", "trigger", SMD_EN_4},
    {"slermes.connector_chain.count", "described_first", SMD_EN_5},
    {"slermes.connector_chain.count", "outcome", SMD_EN_6},
    {"slermes.connector_chain.count", "searches_before_bucket", SMD_EN_7},
    {"slermes.context_peak.count", "limit_hit", SMD_EN_8},
    {"slermes.context_peak.count", "peak_fill_bucket", SMD_EN_9},
    {"slermes.context_peak.count", "window_bucket", SMD_EN_10},
    {"slermes.cron.run", "delivery_kind", SMD_EN_11},
    {"slermes.cron.run", "duration_bucket", SMD_EN_12},
    {"slermes.cron.run", "outcome", SMD_EN_13},
    {"slermes.curator.run.count", "archived_bucket", SMD_EN_14},
    {"slermes.curator.run.count", "created_bucket", SMD_EN_15},
    {"slermes.curator.run.count", "merged_bucket", SMD_EN_16},
    {"slermes.curator.run.count", "outcome", SMD_EN_17},
    {"slermes.curator.run.count", "patched_bucket", SMD_EN_18},
    {"slermes.curator.run.count", "trigger", SMD_EN_19},
    {"slermes.delegation.run.count", "depth", SMD_EN_20},
    {"slermes.delegation.run.count", "mode", SMD_EN_21},
    {"slermes.delegation.run.count", "outcome", SMD_EN_22},
    {"slermes.delegation.run.count", "subagent_count_bucket", SMD_EN_23},
    {"slermes.desktop.action_use", "action", SMD_EN_24},
    {"slermes.desktop.action_use", "count_bucket", SMD_EN_25},
    {"slermes.desktop.action_use", "via", SMD_EN_26},
    {"slermes.desktop.dislike", "direction", SMD_EN_27},
    {"slermes.desktop.dislike", "signal", SMD_EN_28},
    {"slermes.desktop.dislike", "target", SMD_EN_29},
    {"slermes.desktop.feature_use", "area", SMD_EN_30},
    {"slermes.desktop.friction", "detail", SMD_EN_31},
    {"slermes.desktop.friction", "kind", SMD_EN_32},
    {"slermes.desktop.long_frames.sum", "frame_bucket", SMD_EN_33},
    {"slermes.desktop.long_frames.sum", "visible_minutes_bucket", SMD_EN_34},
    {"slermes.desktop.mode_use", "active_minutes_bucket", SMD_EN_35},
    {"slermes.desktop.mode_use", "bot_count_bucket", SMD_EN_36},
    {"slermes.desktop.mode_use", "messages_sent_bucket", SMD_EN_37},
    {"slermes.desktop.mode_use", "mode", SMD_EN_38},
    {"slermes.desktop.onboarding", "event", SMD_EN_39},
    {"slermes.desktop.onboarding", "step", SMD_EN_40},
    {"slermes.engagement.day.count", "active_minutes_bucket", SMD_EN_41},
    {"slermes.engagement.day.count", "active_profile_count_bucket", SMD_EN_42},
    {"slermes.engagement.day.count", "gateway_peak_busy_chats_bucket", SMD_EN_43},
    {"slermes.engagement.day.count", "surfaces_used_count", SMD_EN_44},
    {"slermes.engagement.surface_day.count", "active_minutes_bucket", SMD_EN_45},
    {"slermes.engagement.surface_day.count", "surface", SMD_EN_46},
    {"slermes.execution_backend.count", "backend", SMD_EN_47},
    {"slermes.execution_backend.count", "error_class", SMD_EN_48},
    {"slermes.execution_backend.count", "kind", SMD_EN_49},
    {"slermes.execution_backend.count", "outcome", SMD_EN_50},
    {"slermes.extension.install.count", "failure_class", SMD_EN_51},
    {"slermes.extension.install.count", "kind", SMD_EN_52},
    {"slermes.extension.install.count", "outcome", SMD_EN_53},
    {"slermes.extension.install.count", "registry", SMD_EN_54},
    {"slermes.extension.install.count", "source", SMD_EN_55},
    {"slermes.fallback.count", "error_class", SMD_EN_56},
    {"slermes.feature_adoption.count", "days_since_install_bucket", SMD_EN_57},
    {"slermes.feature_adoption.count", "feature", SMD_EN_58},
    {"slermes.feature_disabled.count", "event", SMD_EN_59},
    {"slermes.feature_disabled.count", "kind", SMD_EN_60},
    {"slermes.feature_disabled.count", "surface", SMD_EN_61},
    {"slermes.file_edit.count", "match_strategy", SMD_EN_62},
    {"slermes.file_edit.count", "mode", SMD_EN_63},
    {"slermes.file_edit.count", "outcome", SMD_EN_64},
    {"slermes.file_edit.count", "tool", SMD_EN_65},
    {"slermes.gateway.busy_arrival.count", "disposition", SMD_EN_66},
    {"slermes.gateway.busy_arrival.count", "wait_bucket", SMD_EN_67},
    {"slermes.gateway.reply_latency", "first_response_bucket", SMD_EN_68},
    {"slermes.install.milestone", "install_age_bucket", SMD_EN_69},
    {"slermes.install.milestone", "milestone", SMD_EN_70},
    {"slermes.install.run", "duration_bucket", SMD_EN_71},
    {"slermes.install.run", "failed_stage", SMD_EN_72},
    {"slermes.install.run", "failure_class", SMD_EN_73},
    {"slermes.install.run", "installer", SMD_EN_74},
    {"slermes.install.run", "outcome", SMD_EN_75},
    {"slermes.install.snapshot", "behind_bucket", SMD_EN_76},
    {"slermes.install.snapshot", "compression_prepare_ahead", SMD_EN_77},
    {"slermes.install.snapshot", "cron_job_count_bucket", SMD_EN_78},
    {"slermes.install.snapshot", "gpu_class", SMD_EN_79},
    {"slermes.install.snapshot", "group_chat_active_7d_count_bucket", SMD_EN_80},
    {"slermes.install.snapshot", "group_chat_count_bucket", SMD_EN_81},
    {"slermes.install.snapshot", "group_chat_created_7d_count_bucket", SMD_EN_82},
    {"slermes.install.snapshot", "group_chat_peer_count_bucket", SMD_EN_83},
    {"slermes.install.snapshot", "hosting", SMD_EN_84},
    {"slermes.install.snapshot", "install_age_bucket", SMD_EN_85},
    {"slermes.install.snapshot", "local_model_provider_used", SMD_EN_86},
    {"slermes.install.snapshot", "mcp_server_count_bucket", SMD_EN_87},
    {"slermes.install.snapshot", "messaging_platform_count_bucket", SMD_EN_88},
    {"slermes.install.snapshot", "plugin_count_bucket", SMD_EN_89},
    {"slermes.install.snapshot", "profile_count_bucket", SMD_EN_90},
    {"slermes.install.snapshot", "ram_bucket", SMD_EN_91},
    {"slermes.install.snapshot", "release_channel", SMD_EN_92},
    {"slermes.install.snapshot", "skill_count_bucket", SMD_EN_93},
    {"slermes.install.snapshot", "terminal_backend", SMD_EN_94},
    {"slermes.install.snapshot", "version_age_bucket", SMD_EN_95},
    {"slermes.loop_guard.count", "detector", SMD_EN_96},
    {"slermes.loop_guard.count", "signal", SMD_EN_97},
    {"slermes.memory.op.count", "failure_class", SMD_EN_98},
    {"slermes.memory.op.count", "op", SMD_EN_99},
    {"slermes.memory.op.count", "origin", SMD_EN_100},
    {"slermes.memory.op.count", "outcome", SMD_EN_101},
    {"slermes.model_call.count", "call_role", SMD_EN_102},
    {"slermes.model_call.count", "locality", SMD_EN_103},
    {"slermes.model_call.count", "model_family", SMD_EN_104},
    {"slermes.model_call.count", "outcome", SMD_EN_105},
    {"slermes.model_call.count", "provider_family", SMD_EN_106},
    {"slermes.model_friction.count", "signal", SMD_EN_107},
    {"slermes.model_reply_issue.count", "issue", SMD_EN_108},
    {"slermes.model_route.count", "call_role", SMD_EN_109},
    {"slermes.model_route.count", "error_class", SMD_EN_110},
    {"slermes.model_route.count", "outcome", SMD_EN_111},
    {"slermes.model_route.count", "ttft_bucket", SMD_EN_112},
    {"slermes.model_switch.count", "execution_surface", SMD_EN_113},
    {"slermes.model_switch_after.count", "turns_before_switch_bucket", SMD_EN_114},
    {"slermes.model_tokens.sum", "call_role", SMD_EN_115},
    {"slermes.model_tokens.sum", "token_type", SMD_EN_116},
    {"slermes.model_tool_quality.count", "call_role", SMD_EN_117},
    {"slermes.model_tool_quality.count", "issue", SMD_EN_118},
    {"slermes.platform.delivery", "failure_class", SMD_EN_119},
    {"slermes.platform.delivery", "outcome", SMD_EN_120},
    {"slermes.platform.health", "error_class", SMD_EN_121},
    {"slermes.platform.health", "event", SMD_EN_122},
    {"slermes.prepared_compaction.count", "event", SMD_EN_123},
    {"slermes.prepared_compaction.count", "failure_class", SMD_EN_124},
    {"slermes.prepared_compaction.count", "origin", SMD_EN_125},
    {"slermes.prepared_compaction.count", "reason", SMD_EN_126},
    {"slermes.prepared_compaction.count", "wait_bucket", SMD_EN_127},
    {"slermes.process.exit", "crash_class", SMD_EN_128},
    {"slermes.process.exit", "exit_kind", SMD_EN_129},
    {"slermes.process.exit", "process_kind", SMD_EN_130},
    {"slermes.provider_setup.count", "event", SMD_EN_131},
    {"slermes.provider_setup.count", "failure_class", SMD_EN_132},
    {"slermes.provider_setup.count", "surface", SMD_EN_133},
    {"slermes.session.count", "active_duration_bucket", SMD_EN_134},
    {"slermes.session.count", "entrypoint", SMD_EN_135},
    {"slermes.session.count", "execution_surface", SMD_EN_136},
    {"slermes.session.count", "failed_turn_count_bucket", SMD_EN_137},
    {"slermes.session.count", "last_outcome", SMD_EN_138},
    {"slermes.session.count", "message_count_bucket", SMD_EN_139},
    {"slermes.session.count", "model_call_count_bucket", SMD_EN_140},
    {"slermes.session.count", "tool_call_count_bucket", SMD_EN_141},
    {"slermes.session.count", "turn_count_bucket", SMD_EN_142},
    {"slermes.setup.completed", "surface", SMD_EN_143},
    {"slermes.skill.lifecycle.count", "action", SMD_EN_144},
    {"slermes.skill.lifecycle.count", "provenance", SMD_EN_145},
    {"slermes.skill.load.count", "post_patch_state", SMD_EN_146},
    {"slermes.skill.load.count", "provenance", SMD_EN_147},
    {"slermes.skill.load.count", "reuse_state", SMD_EN_148},
    {"slermes.skill.load.count", "use_count_bucket", SMD_EN_149},
    {"slermes.slash_command.count", "execution_surface", SMD_EN_150},
    {"slermes.startup.latency", "latency_bucket", SMD_EN_151},
    {"slermes.startup.latency", "surface", SMD_EN_152},
    {"slermes.task_cost.count", "api_calls_bucket", SMD_EN_153},
    {"slermes.task_cost.count", "outcome", SMD_EN_154},
    {"slermes.task_cost.count", "tokens_bucket", SMD_EN_155},
    {"slermes.task_cost.count", "tool_calls_bucket", SMD_EN_156},
    {"slermes.task_run.duration", "duration_bucket", SMD_EN_157},
    {"slermes.task_run.duration", "execution_surface", SMD_EN_158},
    {"slermes.task_run.duration", "outcome", SMD_EN_159},
    {"slermes.task_run.duration", "retry_count_bucket", SMD_EN_160},
    {"slermes.task_run.finished", "duration_bucket", SMD_EN_161},
    {"slermes.task_run.finished", "end_reason", SMD_EN_162},
    {"slermes.task_run.finished", "entrypoint", SMD_EN_163},
    {"slermes.task_run.finished", "execution_surface", SMD_EN_164},
    {"slermes.task_run.finished", "failure_class", SMD_EN_165},
    {"slermes.task_run.finished", "model_call_count_bucket", SMD_EN_166},
    {"slermes.task_run.finished", "outcome", SMD_EN_167},
    {"slermes.task_run.finished", "retry_count_bucket", SMD_EN_168},
    {"slermes.task_run.finished", "termination", SMD_EN_169},
    {"slermes.task_run.finished", "tool_call_count_bucket", SMD_EN_170},
    {"slermes.task_run.started", "entrypoint", SMD_EN_171},
    {"slermes.task_run.started", "execution_surface", SMD_EN_172},
    {"slermes.terminal.outcome.count", "backend", SMD_EN_173},
    {"slermes.terminal.outcome.count", "command_kind", SMD_EN_174},
    {"slermes.terminal.outcome.count", "outcome", SMD_EN_175},
    {"slermes.tool.usage.count", "error_class", SMD_EN_176},
    {"slermes.tool.usage.count", "outcome", SMD_EN_177},
    {"slermes.tool.usage.count", "tool_name", SMD_EN_178},
    {"slermes.tool_approval.count", "attribution", SMD_EN_179},
    {"slermes.tool_approval.count", "outcome", SMD_EN_180},
    {"slermes.tool_batch.count", "connector_share", SMD_EN_181},
    {"slermes.tool_batch.count", "size_bucket", SMD_EN_182},
    {"slermes.tool_call.count", "approval_outcome", SMD_EN_183},
    {"slermes.tool_call.count", "latency_bucket", SMD_EN_184},
    {"slermes.tool_call.count", "outcome", SMD_EN_185},
    {"slermes.tool_call.count", "retry_count_bucket", SMD_EN_186},
    {"slermes.tool_call.count", "tool_category", SMD_EN_187},
    {"slermes.tool_call.latency", "latency_bucket", SMD_EN_188},
    {"slermes.tool_call.latency", "retry_count_bucket", SMD_EN_189},
    {"slermes.tool_call.latency", "tool_category", SMD_EN_190},
    {"slermes.tool_enabled_unused.count", "toolset", SMD_EN_191},
    {"slermes.tool_enabled_unused.count", "used", SMD_EN_192},
    {"slermes.tool_output_truncation.count", "original_size_bucket", SMD_EN_193},
    {"slermes.tool_output_truncation.count", "tool", SMD_EN_194},
    {"slermes.tool_output_truncation.count", "truncated", SMD_EN_195},
    {"slermes.tool_overhead.count", "enabled_tool_count_bucket", SMD_EN_196},
    {"slermes.tool_overhead.count", "execution_surface", SMD_EN_197},
    {"slermes.tool_overhead.count", "tool_schema_tokens_bucket", SMD_EN_198},
    {"slermes.tool_recovery.count", "next_outcome", SMD_EN_199},
    {"slermes.tool_recovery.count", "next_tool", SMD_EN_200},
    {"slermes.tool_recovery.count", "tool", SMD_EN_201},
    {"slermes.tool_search.count", "hits_bucket", SMD_EN_202},
    {"slermes.tool_search.count", "outcome", SMD_EN_203},
    {"slermes.tool_search.count", "scope", SMD_EN_204},
    {"slermes.tool_unavailable.count", "tool_name", SMD_EN_205},
    {"slermes.update.run", "apply_mode", SMD_EN_206},
    {"slermes.update.run", "duration_bucket", SMD_EN_207},
    {"slermes.update.run", "failed_stage", SMD_EN_208},
    {"slermes.update.run", "failure_class", SMD_EN_209},
    {"slermes.update.run", "from_version_age_bucket", SMD_EN_210},
    {"slermes.update.run", "kind", SMD_EN_211},
    {"slermes.update.run", "outcome", SMD_EN_212},
    {"slermes.update.stage", "duration_bucket", SMD_EN_213},
    {"slermes.update.stage", "outcome", SMD_EN_214},
    {"slermes.update.stage", "stage", SMD_EN_215},
    {"slermes.wasted_tokens.count", "reason", SMD_EN_216},
    {"slermes.wasted_tokens.count", "tokens_bucket", SMD_EN_217},
    {NULL, NULL, NULL}
};

static const smd_field_pair CATALOG_FIELDS[] = {
    {"slermes.extension.install.count", "name"},
    {"slermes.gateway.busy_arrival.count", "platform"},
    {"slermes.gateway.reply_latency", "platform"},
    {"slermes.install.snapshot", "display_language"},
    {"slermes.install.snapshot", "memory_provider"},
    {"slermes.memory.op.count", "provider"},
    {"slermes.model_tokens.sum", "aux_task"},
    {"slermes.platform.delivery", "platform"},
    {"slermes.platform.health", "platform"},
    {"slermes.session.count", "platform"},
    {"slermes.skill.load.count", "skill_name"},
    {"slermes.slash_command.count", "command"},
    {"slermes.task_run.finished", "platform"},
    {"slermes.task_run.started", "platform"},
    {NULL, NULL}
};

static const smd_ident_entry IDENT_FIELDS[] = {
    {"slermes.cache_break.count", "model", 256},
    {"slermes.cache_break.count", "provider", 64},
    {"slermes.context_peak.count", "model", 256},
    {"slermes.context_peak.count", "provider", 64},
    {"slermes.desktop.dislike", "setting", 96},
    {"slermes.engagement.day.count", "primary_model", 256},
    {"slermes.engagement.day.count", "primary_provider", 64},
    {"slermes.fallback.count", "from_provider", 64},
    {"slermes.fallback.count", "to_provider", 64},
    {"slermes.feature_disabled.count", "name", 64},
    {"slermes.install.snapshot", "main_provider", 64},
    {"slermes.loop_guard.count", "model", 256},
    {"slermes.loop_guard.count", "provider", 64},
    {"slermes.model_friction.count", "model", 256},
    {"slermes.model_friction.count", "provider", 64},
    {"slermes.model_reply_issue.count", "model", 256},
    {"slermes.model_reply_issue.count", "provider", 64},
    {"slermes.model_route.count", "model", 256},
    {"slermes.model_route.count", "provider", 64},
    {"slermes.model_switch.count", "from_provider", 64},
    {"slermes.model_switch.count", "to_provider", 64},
    {"slermes.model_switch_after.count", "model", 256},
    {"slermes.model_switch_after.count", "provider", 64},
    {"slermes.model_tokens.sum", "model", 256},
    {"slermes.model_tokens.sum", "provider", 64},
    {"slermes.model_tool_quality.count", "model", 256},
    {"slermes.model_tool_quality.count", "provider", 64},
    {"slermes.provider_setup.count", "provider", 64},
    {"slermes.setup.completed", "provider", 64},
    {"slermes.task_cost.count", "model", 256},
    {"slermes.task_cost.count", "provider", 64},
    {"slermes.tool_batch.count", "model", 256},
    {"slermes.tool_batch.count", "provider", 64},
    {"slermes.tool_recovery.count", "model", 256},
    {"slermes.tool_recovery.count", "provider", 64},
    {"slermes.tool_unavailable.count", "model", 256},
    {"slermes.tool_unavailable.count", "provider", 64},
    {"slermes.wasted_tokens.count", "model", 256},
    {"slermes.wasted_tokens.count", "provider", 64},
    {NULL, NULL, 0}
};

static const char *const CONTRACT_METRICS[] = {
    "slermes.cache_break.count",
    "slermes.client.active",
    "slermes.compression.count",
    "slermes.connector_chain.count",
    "slermes.context_peak.count",
    "slermes.cron.run",
    "slermes.curator.run.count",
    "slermes.delegation.run.count",
    "slermes.desktop.action_use",
    "slermes.desktop.dislike",
    "slermes.desktop.feature_use",
    "slermes.desktop.friction",
    "slermes.desktop.long_frames.sum",
    "slermes.desktop.mode_use",
    "slermes.desktop.onboarding",
    "slermes.engagement.day.count",
    "slermes.engagement.surface_day.count",
    "slermes.execution_backend.count",
    "slermes.extension.install.count",
    "slermes.fallback.count",
    "slermes.feature_adoption.count",
    "slermes.feature_disabled.count",
    "slermes.file_edit.count",
    "slermes.gateway.busy_arrival.count",
    "slermes.gateway.reply_latency",
    "slermes.install.milestone",
    "slermes.install.run",
    "slermes.install.snapshot",
    "slermes.loop_guard.count",
    "slermes.memory.op.count",
    "slermes.model_call.count",
    "slermes.model_friction.count",
    "slermes.model_reply_issue.count",
    "slermes.model_route.count",
    "slermes.model_switch.count",
    "slermes.model_switch_after.count",
    "slermes.model_tokens.sum",
    "slermes.model_tool_quality.count",
    "slermes.platform.delivery",
    "slermes.platform.health",
    "slermes.prepared_compaction.count",
    "slermes.process.exit",
    "slermes.provider_setup.count",
    "slermes.session.count",
    "slermes.setup.completed",
    "slermes.skill.lifecycle.count",
    "slermes.skill.load.count",
    "slermes.slash_command.count",
    "slermes.startup.latency",
    "slermes.task_cost.count",
    "slermes.task_run.duration",
    "slermes.task_run.finished",
    "slermes.task_run.started",
    "slermes.terminal.outcome.count",
    "slermes.tool.usage.count",
    "slermes.tool_approval.count",
    "slermes.tool_batch.count",
    "slermes.tool_call.count",
    "slermes.tool_call.latency",
    "slermes.tool_enabled_unused.count",
    "slermes.tool_output_truncation.count",
    "slermes.tool_overhead.count",
    "slermes.tool_recovery.count",
    "slermes.tool_search.count",
    "slermes.tool_unavailable.count",
    "slermes.update.run",
    "slermes.update.stage",
    "slermes.wasted_tokens.count",
    NULL
};
/* --- END GENERATED: shared-metrics contract tables --- */

static const char *smd_metric_key(const json_t *metric_name) {
    return (metric_name && metric_name->type == JSON_STRING) ? metric_name->str_val : NULL;
}

/* Exact set equality between the input object's key set and a table row. */
static int smd_fields_equal(const json_t *dims, const char *const *fields) {
    size_t want = 0, i, j;
    if (!fields) return 0;
    if (!dims || dims->type != JSON_OBJECT) return 0;
    while (fields[want]) want++;
    if (want != dims->c.count) return 0;
    for (i = 0; i < dims->c.count; i++) {
        const char *key = dims->c.keys[i];
        int found = 0;
        for (j = 0; fields[j]; j++) {
            if (key && !strcmp(key, fields[j])) { found = 1; break; }
        }
        if (!found) return 0;
    }
    return 1;
}

static const char *const *smd_metric_fields_for(const char *metric) {
    size_t i;
    if (!metric) return NULL;
    for (i = 0; METRIC_FIELDS[i].metric; i++) {
        if (!strcmp(METRIC_FIELDS[i].metric, metric)) return METRIC_FIELDS[i].fields;
    }
    return NULL;
}

static int smd_legacy_match(const char *metric, const json_t *dims) {
    size_t i;
    if (!metric) return 0;
    for (i = 0; LEGACY_SETS[i].metric; i++) {
        if (strcmp(LEGACY_SETS[i].metric, metric)) continue;
        if (smd_fields_equal(dims, LEGACY_SETS[i].fields)) return 1;
    }
    return 0;
}

/* The `_COUNTER_DIMENSION_VALUES[metric][field]` closed set, looking through the
 * caller's catalog snapshot for the fields the contract backs with a catalog. */
static const char *const *smd_allowed_static(const char *metric, const char *field,
                                            size_t *count) {
    size_t i;
    *count = 0;
    for (i = 0; ENUM_VALUES[i].metric; i++) {
        if (!strcmp(ENUM_VALUES[i].metric, metric) && !strcmp(ENUM_VALUES[i].field, field)) {
            size_t n = 0;
            while (ENUM_VALUES[i].values[n]) n++;
            *count = n;
            return ENUM_VALUES[i].values;
        }
    }
    return NULL;
}

/* `_COUNTER_DIMENSION_VALUES[metric_name]` -- a missing key is a KeyError. */
static int smd_metric_known(const char *metric) {
    size_t i;
    if (!metric) return 0;
    for (i = 0; CONTRACT_METRICS[i]; i++) {
        if (!strcmp(CONTRACT_METRICS[i], metric)) return 1;
    }
    return 0;
}

static int smd_field_in_contract(const char *metric, const char *field) {
    size_t i;
    for (i = 0; ENUM_VALUES[i].metric; i++) {
        if (!strcmp(ENUM_VALUES[i].metric, metric) && !strcmp(ENUM_VALUES[i].field, field)) return 1;
    }
    for (i = 0; CATALOG_FIELDS[i].metric; i++) {
        if (!strcmp(CATALOG_FIELDS[i].metric, metric) && !strcmp(CATALOG_FIELDS[i].field, field)) return 1;
    }
    return 0;
}

static int smd_ident_max_length(const char *metric, const char *field, int *found) {
    size_t i;
    *found = 0;
    for (i = 0; IDENT_FIELDS[i].metric; i++) {
        if (!strcmp(IDENT_FIELDS[i].metric, metric) && !strcmp(IDENT_FIELDS[i].field, field)) {
            *found = 1;
            return IDENT_FIELDS[i].max_length;
        }
    }
    return 0;
}

/* `_metric_identifier(value, max_length=...)`, caller frees. */
char *w21_sharedmetr_b6c0a5_metric_identifier(const char *value, int max_length) {
    static const char *const START = "abcdefghijklmnopqrstuvwxyz0123456789";
    static const char *const CHARS = "abcdefghijklmnopqrstuvwxyz0123456789._:/@+-";
    const char *p, *end;
    char *out;
    size_t n, i;

    if (!value) return NULL;  /* not a str -> this port's caller passes NULL */
    p = value;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\v' || *p == '\f') p++;
    end = p + strlen(p);
    while (end > p && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r' ||
                       end[-1] == '\v' || end[-1] == '\f')) end--;
    n = (size_t)(end - p);
    out = (char *)malloc(n + 1);
    if (!out) return NULL;
    for (i = 0; i < n; i++) {
        char c = p[i];
        out[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
    }
    out[n] = '\0';

    if (n == 0 || (long)n > (long)max_length || !strchr(START, out[0])) {
        free(out);
        return NULL;  /* "unknown" */
    }
    for (i = 0; i < n; i++) {
        if (!out[i] || !strchr(CHARS, out[i])) { free(out); return NULL; }
    }
    return out;
}

json_t *w21_sharedmetr_b6c0a5_shape_known(const json_t *metric_name, const json_t *dimensions) {
    const char *metric = smd_metric_key(metric_name);
    const char *const *fields;
    if (!metric) return json_bool(0);
    fields = smd_metric_fields_for(metric);
    if (fields && smd_fields_equal(dimensions, fields)) return json_bool(1);
    return json_bool(smd_legacy_match(metric, dimensions));
}

static json_t *smd_ok(json_t *value) {
    json_t *out = json_object();
    json_set(out, "status", json_string("ok"));
    json_set(out, "value", value);
    return out;
}

static json_t *smd_key_error(const char *key) {
    char msg[512];
    json_t *out = json_object();
    snprintf(msg, sizeof(msg), "'%s'", key ? key : "");
    json_set(out, "status", json_string("error"));
    json_set(out, "type", json_string("KeyError"));
    json_set(out, "message", json_string(msg));
    return out;
}

/* `value in allowed` over a static set or the caller's catalog list. */
static int smd_in_allowed(const json_t *catalog, const char *metric, const char *field,
                          const char *value) {
    size_t n = 0, i;
    const char *const *set = smd_allowed_static(metric, field, &n);
    if (set) {
        for (i = 0; i < n; i++) {
            if (set[i] && !strcmp(set[i], value)) return 1;
        }
        return 0;
    }
    if (catalog && catalog->type == JSON_OBJECT) {
        json_t *per_metric = json_obj_get(catalog, metric);
        json_t *list = (per_metric && per_metric->type == JSON_OBJECT) ? json_obj_get(per_metric, field) : NULL;
        if (list && list->type == JSON_ARRAY) {
            for (i = 0; i < list->c.count; i++) {
                json_t *v = list->c.items[i];
                if (v && v->type == JSON_STRING && v->str_val && !strcmp(v->str_val, value)) return 1;
            }
        }
    }
    return 0;
}

/* `next((b for b in ("custom","other","unknown") if b in allowed), None)` */
static const char *smd_fallback(const json_t *catalog, const char *metric, const char *field) {
    static const char *const BUCKETS[] = {"custom", "other", "unknown", NULL};
    int i;
    for (i = 0; BUCKETS[i]; i++) {
        if (smd_in_allowed(catalog, metric, field, BUCKETS[i])) return BUCKETS[i];
    }
    return NULL;
}

json_t *w21_sharedmetr_b6c0a5_conform(const json_t *metric_name, const json_t *dimensions,
                                      const json_t *catalog) {
    const char *metric = smd_metric_key(metric_name);
    json_t *conformed;
    size_t i;

    if (!metric || !smd_metric_known(metric)) return smd_key_error(metric);
    if (!dimensions || dimensions->type != JSON_OBJECT) return smd_ok(json_null());

    conformed = json_object();
    for (i = 0; i < dimensions->c.count; i++) {
        const char *field = dimensions->c.keys[i];
        json_t *value = dimensions->c.items[i];
        int ident_found = 0;
        int max_length;

        /* `if not isinstance(value, str): return None` */
        if (!value || value->type != JSON_STRING || !value->str_val) {
            json_free(conformed);
            return smd_ok(json_null());
        }
        max_length = smd_ident_max_length(metric, field, &ident_found);
        if (ident_found) {
            char *ident = w21_sharedmetr_b6c0a5_metric_identifier(value->str_val, max_length);
            int same = ident && !strcmp(ident, value->str_val);
            free(ident);
            if (!same) {
                json_free(conformed);
                return smd_ok(json_null());
            }
            json_set(conformed, field, json_copy(value));
            continue;
        }
        if (!smd_field_in_contract(metric, field)) {
            json_free(conformed);
            return smd_key_error(field);
        }
        if (smd_in_allowed(catalog, metric, field, value->str_val)) {
            json_set(conformed, field, json_copy(value));
            continue;
        }
        {
            const char *bucket = smd_fallback(catalog, metric, field);
            if (!bucket) {
                json_free(conformed);
                return smd_ok(json_null());
            }
            json_set(conformed, field, json_string(bucket));
        }
    }
    return smd_ok(conformed);
}

json_t *w21_sharedmetr_b6c0a5_contract_shape(void) {
    json_t *out = json_object();
    size_t i, metrics = 0, slots = 0, legacy = 0, enums = 0, values = 0, catalog = 0, idents = 0;
    for (i = 0; METRIC_FIELDS[i].metric; i++) {
        size_t j = 0;
        metrics++;
        while (METRIC_FIELDS[i].fields[j]) j++;
        slots += j;
    }
    for (i = 0; LEGACY_SETS[i].metric; i++) legacy++;
    for (i = 0; ENUM_VALUES[i].metric; i++) {
        size_t j = 0;
        enums++;
        while (ENUM_VALUES[i].values[j]) j++;
        values += j;
    }
    for (i = 0; CATALOG_FIELDS[i].metric; i++) catalog++;
    for (i = 0; IDENT_FIELDS[i].metric; i++) idents++;
    json_set(out, "metrics", json_number((double)metrics));
    json_set(out, "metric_field_slots", json_number((double)slots));
    json_set(out, "legacy_sets", json_number((double)legacy));
    json_set(out, "static_enum_fields", json_number((double)enums));
    json_set(out, "catalog_fields", json_number((double)catalog));
    json_set(out, "ident_fields", json_number((double)idents));
    json_set(out, "enum_values", json_number((double)values));
    return out;
}
