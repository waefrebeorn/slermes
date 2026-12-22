/*
 * shared_metrics_contract.c — C home for upstream Slermes slermes_cli/observability/shared_metrics_contract.py.
 * STATUS: C HOME CREATED — behavior port PENDING. This file is provenance,
 *          not verified parity. It is deliberately not linked into the build.
 * PoP: slermes_cli_observability_shared_metrics_contract_pending @ slermes_cli/observability/shared_metrics_contract.py:<module>
 */
#include <stddef.h>

/* Module-level literal constants mirrored from the Python source. */
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SCHEMA_KEY = "slermes.metrics.schema_version";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_COMMIT_TICKET_KEY = "slermes.shared_metrics.commit_ticket";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SCHEMA_VERSION = "slermes.metrics.event.v4";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_CALL_SCOPE = "slermes.model_call";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_CALL_PROFILE_MODEL = "unknown";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TASK_SCOPE = "slermes.task_run";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_CALL_SCOPE = "slermes.tool_call";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_CLIENT_ACTIVE_MARK = "slermes.client.active";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_APPROVAL_MARK = "slermes.tool_approval";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SKILL_LIFECYCLE_MARK = "slermes.skill.lifecycle";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SKILL_LOAD_MARK = "slermes.skill.load";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_INSTALL_SNAPSHOT_MARK = "slermes.install.snapshot";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SESSION_MARK = "slermes.session";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SETUP_COMPLETED_MARK = "slermes.setup.completed";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_TOKENS_MARK = "slermes.model_tokens";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_COMPRESSION_MARK = "slermes.compression";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_SWITCH_MARK = "slermes.model_switch";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_FALLBACK_MARK = "slermes.fallback";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SLASH_COMMAND_MARK = "slermes.slash_command";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_EXTENSION_INSTALL_MARK = "slermes.extension.install";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_STARTUP_LATENCY_MARK = "slermes.startup.latency";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SUBSCRIBER_NAME = "slermes.nemo_relay.shared_metrics";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_CLIENT_ACTIVE_METRIC = "slermes.client.active";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_LEGACY_MODEL_CALL_METRIC = "slermes.model_call.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_ROUTE_METRIC = "slermes.model_route.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TASK_STARTED_METRIC = "slermes.task_run.started";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TASK_FINISHED_METRIC = "slermes.task_run.finished";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TASK_DURATION_METRIC = "slermes.task_run.duration";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_CALL_METRIC = "slermes.tool_call.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_LATENCY_METRIC = "slermes.tool_call.latency";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_APPROVAL_METRIC = "slermes.tool_approval.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SKILL_LIFECYCLE_METRIC = "slermes.skill.lifecycle.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SKILL_LOAD_METRIC = "slermes.skill.load.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_USAGE_METRIC = "slermes.tool.usage.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_INSTALL_SNAPSHOT_METRIC = "slermes.install.snapshot";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SESSION_METRIC = "slermes.session.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MILESTONE_METRIC = "slermes.install.milestone";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SETUP_COMPLETED_METRIC = "slermes.setup.completed";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_TOKENS_METRIC = "slermes.model_tokens.sum";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_COMPRESSION_METRIC = "slermes.compression.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_SWITCH_METRIC = "slermes.model_switch.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_FALLBACK_METRIC = "slermes.fallback.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_SLASH_COMMAND_METRIC = "slermes.slash_command.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_EXTENSION_INSTALL_METRIC = "slermes.extension.install.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MEMORY_OP_MARK = "slermes.memory.op";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_CURATOR_RUN_MARK = "slermes.curator.run";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_DELEGATION_RUN_MARK = "slermes.delegation.run";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_EXECUTION_BACKEND_MARK = "slermes.execution_backend";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MEMORY_OP_METRIC = "slermes.memory.op.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_CURATOR_RUN_METRIC = "slermes.curator.run.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_DELEGATION_RUN_METRIC = "slermes.delegation.run.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_EXECUTION_BACKEND_METRIC = "slermes.execution_backend.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_TOOL_QUALITY_MARK = "slermes.model_tool_quality";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_FRICTION_MARK = "slermes.model_friction";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_CONTEXT_PEAK_MARK = "slermes.context_peak";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_TOOL_QUALITY_METRIC = "slermes.model_tool_quality.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_FRICTION_METRIC = "slermes.model_friction.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_CONTEXT_PEAK_METRIC = "slermes.context_peak.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_STARTUP_LATENCY_METRIC = "slermes.startup.latency";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_ENGAGEMENT_TURN_MARK = "slermes.engagement.turn";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_ENGAGEMENT_DAY_METRIC = "slermes.engagement.day.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_ENGAGEMENT_SURFACE_METRIC = "slermes.engagement.surface_day.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_SWITCH_AFTER_MARK = "slermes.model_switch_after";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_SWITCH_AFTER_METRIC = "slermes.model_switch_after.count";
static long long slermes_cli_observability_shared_metrics_contract_CONST_MODEL_IDENTIFIER_MAX_LENGTH = 256;
static long long slermes_cli_observability_shared_metrics_contract_CONST_PROVIDER_IDENTIFIER_MAX_LENGTH = 64;
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_FEATURE_ADOPTION_METRIC = "slermes.feature_adoption.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_FEATURE_USED_MARK = "slermes.feature.used";
static long long slermes_cli_observability_shared_metrics_contract_CONST_FEATURE_DISABLED_NAME_MAX_LENGTH = 64;
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_FILE_EDIT_MARK = "slermes.file_edit";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_LOOP_GUARD_MARK = "slermes.loop_guard";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_RECOVERY_MARK = "slermes.tool_recovery";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TERMINAL_OUTCOME_MARK = "slermes.terminal.outcome";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_REPLY_ISSUE_MARK = "slermes.model_reply_issue";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_FILE_EDIT_METRIC = "slermes.file_edit.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_LOOP_GUARD_METRIC = "slermes.loop_guard.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TOOL_RECOVERY_METRIC = "slermes.tool_recovery.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_TERMINAL_OUTCOME_METRIC = "slermes.terminal.outcome.count";
static const char *const slermes_cli_observability_shared_metrics_contract_CONST_MODEL_REPLY_ISSUE_METRIC = "slermes.model_reply_issue.count";
static long long slermes_cli_observability_shared_metrics_contract_CONST_DESKTOP_SETTING_KEY_MAX_LENGTH = 96;

void slermes_cli_observability_shared_metrics_contract_port_pending(void) { (void)0; }
