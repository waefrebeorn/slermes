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

# Dead ported functions — measured

A ported function that nothing calls cannot be exercised by any test, and cannot fail. This is the measurement of how many
the Slermes port has.

## Method

For every harness `t_port_*.c`:

1. Take the port files it includes.
2. Read the `/* PoP: <symbol> @ ... */` markers — the functions the port claims to implement.
3. Walk the port file's own call graph from whatever symbols the harness names (not just PoP-marked ones — a dispatcher
   entry like `kpa2_run(io, func, in)` is what the harness calls), and mark everything reachable.
4. A PoP symbol outside that closure has no case.
5. Of those, keep the symbols that appear nowhere in `src/` or `lib/` except their own file, and at most twice inside it
   (the PoP comment and the definition). Twice means: never called, not even by a table entry or another function.

## Result

**657 ported functions are dead** across 96 files. A further 497 appear again inside their own file — dispatcher tables and
internal calls — so they are reachable through an entry point the harness does not name; those are a separate question and
are not counted here.

| port file | dead | examples |
|---|---|---|
| `run.c` | 92 | `gateway_runner_close_all_session_db_handles`, `gateway_runner_handle_message`, `gw_adapter_credential_claim`, `gw_adapter_listener_claim`, `gw_async_delegation_group_key` … |
| `model_metadata.c` | 34 | `agent_model_metadata_u_codex_oauth_token_fingerprint`, `agent_model_metadata_u_context_cache_key`, `agent_model_metadata_u_endpoint_scoped_context_length`, `agent_model_metadata_u_estimate_message_tokens_without_images`, `agent_model_metadata_u_estimate_tokens_rough` … |
| `usage_tracking_flow.c` | 27 | `ut_account_limit_lines`, `ut_apply_header_gauge`, `ut_bp_window`, `ut_call_plugin_usage_hook`, `ut_codex_banked_resets` … |
| `doctor_helpers.c` | 22 | `doctor_apply_tool_availability_overrides`, `doctor_build_apikey_providers_list`, `doctor_check_fail`, `doctor_check_info`, `doctor_check_ok` … |
| `chat_completion_helpers_flow.c` | 21 | `cch2_candidate_pool_exhausted`, `cch2_cloud_stale_timeout`, `cch2_cloud_stale_timeout_for`, `cch2_fallback_api_mode_hint`, `cch2_fallback_chain_exhausted` … |
| `delegate.c` | 17 | `delegate_acp_binary_available`, `delegate_build_child_system_prompt`, `delegate_build_role_param_description`, `delegate_build_tasks_param_description`, `delegate_build_top_level_description` … |
| `tui_methods_voice_flow.c` | 16 | `_any_session_running`, `_arm_barge_listener_if_enabled`, `_caller_transport`, `_capture_live`, `_deliver_fd_transcript` … |
| `usage_pricing_flow.c` | 16 | `up2_anthropic_fast_mode_entry`, `up2_cache_write_buckets`, `up2_cache_write_tiers`, `up2_first_nonzero`, `up2_host` … |
| `account_usage_flow2.c` | 15 | `au2_cached_account_usage`, `au2_claim_refresh`, `au2_data`, `au2_get_json`, `au2_has_account_usage` … |
| `acp_tools_flow2.c` | 15 | `at2__format_browser_result`, `at2__format_delegate_result`, `at2__format_edit_result`, `at2__format_execute_code_result`, `at2__format_media_or_cron_result` … |
| `fallback_cooldown_flow.c` | 15 | `fc_arm_rate_limit_cooldown`, `fc_drop_credentials_of_other_route`, `fc_drop_stale_model_route`, `fc_error_obj`, `fc_has_usage_limit_transient_signal` … |
| `chat_completion_helpers_flow3.c` | 13 | `cch3_accept_chat_chunk`, `cch3_add`, `cch3_after_first`, `cch3_chunk_identity`, `cch3_close_stream_handle` … |
| `config_py_pure.c` | 13 | `config_coerce_config_version`, `config_format_config_get_value`, `config_is_env_config_key`, `config_py_chown_to_hermes_uid`, `config_py_custom_provider_entry_to_provider_config` … |
| `backup_flow3.c` | 12 | `capped_errors`, `collect_external_entries`, `create_prefixed_full_backup`, `import_members`, `is_link_path` … |
| `kanban_tools.c` | 12 | `enforce_worker_task_ownership`, `parse_bool_arg`, `stamp_worker_session_metadata`, `task_summary_dict`, `tools_kanban_tools_heartbeat_current_worker_from_env` … |
| `scheduler_runtime.c` | 12 | `scheduler_get_lock_paths`, `scheduler_get_parallel_pool`, `scheduler_get_sequential_pool`, `scheduler_interpreter_shutting_down`, `scheduler_mark_running_jobs_interrupted` … |
| `models.c` | 11 | `auth_is_token_expired`, `auth_token_path`, `banner_git_stdout`, `models_cache_entry_valid`, `models_compute_sale_discount_batch3` … |
| `signal_adapter_flow2.c` | 11 | `sig2_format_message`, `sig2_get_chat_info`, `sig2_on_processing_complete`, `sig2_on_processing_start`, `sig2_remove_reaction` … |
| `checkpoint_manager.c` | 10 | `checkpoint_manager_restore`, `cli_tools_checkpoint_manager__drop_oversize_from_index`, `cli_tools_checkpoint_manager__enforce_size_cap`, `cli_tools_checkpoint_manager__parse_shortstat`, `cli_tools_checkpoint_manager_ensure_checkpoint` … |
| `codex_runtime.c` | 10 | `agent_codex_runtime_make_codex_app_server_event_bridge`, `agent_codex_runtime_u_codex_item_completion_payload`, `agent_codex_runtime_u_codex_item_to_args`, `agent_codex_runtime_u_codex_item_to_preview`, `agent_codex_runtime_u_codex_item_to_tool_name` … |
| `file_operations.c` | 10 | `file_ops_add_line_numbers`, `file_ops_detect_file_line_ending`, `file_ops_detect_line_ending`, `file_ops_file_has_bom`, `file_ops_normalize_line_endings` … |
| `platforms_base_media.c` | 10 | `base_platform_file_is_recently_produced`, `base_platform_get_audio_cache_dir`, `base_platform_get_document_cache_dir`, `base_platform_get_image_cache_dir`, `base_platform_get_video_cache_dir` … |
| `run_gaps.c` | 10 | `async_profile_runtime_scope`, `bind_voice_input_callback`, `deep_merge_request_overrides`, `discover_gateway_mcp_tools`, `load_profile_secret_scope` … |
| `web_server_gaps.c` | 10 | `broadcast_gateway_session_info`, `dashboard_skew_restart_hint`, `external_process_cli_command`, `forward_cron_fire_to_gateway`, `gateway_intentionally_stopped` … |
| `error_classifier_flow2.c` | 9 | `ec2_account_gates_model`, `ec2_by_message`, `ec2_classify_image_tool_422`, `ec2_has_large_inline_image`, `ec2_is_byte_size_limit_message` … |
| `gw_conn_normalize_flow2.c` | 9 | `gcn2_add`, `gcn2_check_label`, `gcn2_connection_id_for_label`, `gcn2_remote_input`, `gcn2_remote_like_clean` … |
| `kanban_db.c` | 8 | `kanban_goal_run_status`, `kanban_invalidate_descendants`, `kanban_reconcile_orphaned`, `kanban_resume_status_from_events`, `kanban_retry_status_for_run` … |
| `voice_mode.c` | 8 | `voice_check_plugin_stt_provider`, `voice_default_input_samplerate`, `voice_full_duplex_listen`, `voice_import_numpy`, `voice_play_audio_file_impl` … |
| `backup_gaps.c` | 7 | `detect_prefix`, `extract_member_atomically`, `get_config_path_value`, `import_db_member`, `read_raw_yaml_dict` … |
| `context_references_flow.c` | 7 | `cr_drain_entry`, `cr_format_file_reference_entry`, `cr_is_under_entry`, `cr_next_line_entry`, `cr_on_disk_reference_block_entry` … |
| `scheduler_delivery.c` | 7 | `scheduler_cron_delivery_targets`, `scheduler_cwd_lock_timeout_seconds`, `scheduler_origin_delivery_thread`, `scheduler_origin_thread_is_stale`, `scheduler_preflight_check_delivery` … |
| `tool_result_storage.c` | 7 | `_is_host_side_env`, `_prune_spillover_once`, `_sandbox_visible_spillover_path`, `_write_to_spillover`, `cli_tools_tool_result_storage__heredoc_marker` … |
| `account_usage_nous_flow2.c` | 6 | `aun2_build_credits_view`, `aun2_build_nous_credits_snapshot`, `aun2_fmt_usd`, `aun2_is_finite_num`, `aun2_nous_credits_lines` … |
| `cli_gaps.c` | 6 | `cache_hit_rate`, `cache_hit_rate_style`, `fetch_remote_branch_heads`, `get_status_bar_field_set`, `pet_kitty_payload_for` … |
| `managed_tool_gateway.c` | 6 | `cli_tools_managed_tool_gateway__read_user_token_override`, `cli_tools_managed_tool_gateway_is_managed_nous_gateway_url`, `cli_tools_managed_tool_gateway_managed_gateway_auth_headers`, `cli_tools_managed_tool_gateway_managed_vendor_base_path`, `cli_tools_managed_tool_gateway_managed_vendor_endpoints` … |
| `skills_guard_flow.c` | 6 | `sg_demote_inert_path_reference`, `sg_mask_markdown_link_destinations`, `sg_mask_prose_link_destinations`, `sg_resolve_trust_level`, `sg_should_allow_install` … |
| `web_deps.c` | 6 | `web_deps_get_dashboard_health`, `web_deps_get_session_token`, `web_deps_has_valid_session_token`, `web_deps_late`, `web_deps_late_attr` … |
| `code_execution_tool_gaps.c` | 5 | `build_child_env`, `finish_remote_kernel_result`, `format_interrupted_output`, `probe_python`, `spill_full_stdout` |
| `image_generation_tool.c` | 5 | `image_gen_build_no_backend_setup_message`, `image_gen_check_image_generation_requirements`, `image_gen_is_krea_model`, `tools_image_generation_tool_check_image_generation_requirements`, `tools_image_generation_tool_u_dispatch_to_plugin_provider` |
| `local_gaps.c` | 5 | `build_hermes_repo_root_aliases`, `default_terminal_temp_dir`, `get_hermes_site_packages`, `plugin_terminal_env_strip_keys`, `validated_runtime_venv` |
| `platforms_signal_rate_limit.c` | 5 | `cli_gateway_platforms_signal_rate_limit__refill`, `cli_gateway_platforms_signal_rate_limit__update_from_response`, `cli_gateway_platforms_signal_rate_limit_acquire`, `cli_gateway_platforms_signal_rate_limit_estimate_wait`, `cli_gateway_platforms_signal_rate_limit_feedback` |
| `shutdown_forensics.c` | 5 | `forensics_check_systemd_timing`, `forensics_context_to_json`, `forensics_format_context`, `forensics_snapshot_context`, `forensics_spawn_diagnostic` |
| `browser_lightpanda_gaps.c` | 4 | `home_candidates`, `http_cache_dir`, `pick_free_loopback_port`, `read_log_tail` |
| `context_compressor_gaps.c` | 4 | `find_inflight_user_task`, `last_template_visible_role`, `reappend_inflight_user_task`, `set_anti_thrash_recovery_deadline` |
| `errors.c` | 4 | `errors_code`, `errors_is_empty_stream`, `errors_is_ssl_configuration`, `errors_name` |
| `model_metadata_gaps.c` | 4 | `endpoint_disk_cache_get`, `endpoint_disk_cache_put`, `get_endpoint_metadata_cache_path`, `strip_stale_thinking_for_estimate` |
| `tool_backend_helpers.c` | 4 | `cli_tools_tool_backend_helpers_nous_tool_gateway_unavailable_message`, `tools_tool_backend_helpers__str_or_none`, `tools_tool_backend_helpers_selection_error`, `tools_tool_backend_helpers_selection_exists` |
| `tts_tool.c` | 4 | `tts_build_audio_delivery_files`, `tts_concat_audio_files`, `tts_pack_audio_files`, `tts_text_to_speech_single` |
| `checkpoint_manager_gaps.c` | 3 | `hash_file`, `load_ledger`, `safe_restore_plan` |
| `conversation_compression_gaps2.c` | 3 | `emit_progress_status`, `record_codex_compaction_failure`, `replace_message_content` |
| `file_tools_gaps.c` | 3 | `get_real_hermes_home`, `protected_instruction_config`, `request_protected_instruction_approval` |
| `hardware_gaps.c` | 3 | `cuda_driver_pool`, `engine_device_pool`, `nvidia_smi_path` |
| `nous_rate_guard_flow2.c` | 3 | `nrg2_is_exhausted`, `nrg2_is_long_welcome_rate_limit`, `nrg2_welcome_refusal_from_headers` |
| `prompt_builder.c` | 3 | `build_snapshot_entry`, `load_skills_snapshot`, `write_skills_snapshot` |
| `route_identity_flow.c` | 3 | `rid_base_url_path`, `rid_same_base_url_origin`, `rid_should_clear_context_pin_async` |
| `skills_ast_audit.c` | 3 | `_is_importlib`, `cli_tools_skills_ast_audit_ast_scan_path`, `cli_tools_skills_ast_audit_format_ast_report` |
| `tool_dispatch_flow2.c` | 3 | `td2_quiet`, `td2_short`, `td2_str_or_none` |
| `video_generation_tool.c` | 3 | `cli_tools_video_generation_tool__build_dynamic_video_schema`, `tools_video_generation_tool_u_handle_video_generate`, `tools_video_generation_tool_u_resolve_active_provider` |
| `agent_gaps.c` | 2 | `reserved_session_id`, `task_parameters` |
| `backup_flow2.c` | 2 | `prune_incomplete_zips`, `prune_prefixed_zips` |
| `clarify_gateway.c` | 2 | `cli_tools_clarify_gateway_has_pending`, `cli_tools_clarify_gateway_resolve_text_response_for_session` |
| `conversation_compression_gaps.c` | 2 | `record_stall_interrupted_backoff`, `refresh_agent_tool_definitions` |
| `delegate_child_run_flow2.c` | 2 | `dcr2_budget_warning_text`, `dcr2_is_image_url` |
| `file_operations_gaps.c` | 2 | `acquire_filename_search_roots`, `filename_search_root_keys` |
| `learning_mutations.c` | 2 | `learning_mutations_clear_skill_cache`, `learning_mutations_node_detail` |
| `memory_setup.c` | 2 | `cli_hermes_cli_memory_setup__prompt`, `hermes_cli_memory_setup_u_env_line_safe` |
| `models_helpers.c` | 2 | `models_clamp_reasoning_effort_to_supported`, `provider_catalog_names` |
| `response_filters.c` | 2 | `gateway_response_filters_u_canonical_silence_candidates`, `gateway_response_filters_u_strip_edge_silence_punctuation` |
| `tool_dispatch_helpers_gaps.c` | 2 | `normalize_tool_call_id`, `peel_bridge_call` |
| `tool_output_limits.c` | 2 | `cli_tools_tool_output_limits__coerce_positive_int`, `cli_tools_tool_output_limits_get_tool_output_limits` |
| `update_restart_recovery_gaps.c` | 2 | `child_environment`, `systemd_unit_candidates` |
| `web_tools.c` | 2 | `_keyless_rescue_enabled`, `_tavily_explicitly_configured` |
| `approval_gaps.c` | 1 | `mask_quoted_prose` |
| `auth_gaps.c` | 1 | `is_same_auth_store` |
| `backup_flow4.c` | 1 | `lock_op` |
| `buzz_adapter_flow2.c` | 1 | `ba2_hex_to_npub` |
| `curator.c` | 1 | `agent_curator_cron_referenced_skills` |
| `delegation_context.c` | 1 | `_fenced_kanban_root` |
| `env_passthrough.c` | 1 | `cli_tools_env_passthrough__get_allowed` |
| `gguf_gaps.c` | 1 | `arch_key` |
| `hosted_room_discussion_gaps.c` | 1 | `zero_based_int` |
| `nous_auth_keepalive_gaps.c` | 1 | `nous_config` |
| `process_bootstrap.c` | 1 | `_uses_codex_cloud_transport` |
| `run_busy_flow2.c` | 1 | `rb2_gateway_idle_command_handlers` |
| `run_notifications_flow3.c` | 1 | `rn3_served_api_server_event_scope` |
| `scheduler_script.c` | 1 | `scheduler_read_pyvenv_cfg` |
| `secrets.c` | 1 | `hermes_secrets_cleanup` |
| `sse_done_gaps.c` | 1 | `consume_line` |
| `status_gaps.c` | 1 | `pid_record_belongs_to_current_profile` |
| `terminal_tool_gaps.c` | 1 | `current_session_key` |
| `todo_tool.c` | 1 | `todo_tool__validate` |
| `tool_executor_gaps.c` | 1 | `authorization_gate_lock_timeout` |
| `url_safety.c` | 1 | `url_safety_redirect_target_from_response` |
| `vision_helpers.c` | 1 | `vision_detect_image_mime_from_bytes` |
| `vision_tools_gaps.c` | 1 | `supported_media_types` |
| `website_policy.c` | 1 | `tools_website_policy_check_website_access` |

## Why this matters more than coverage

A dead function is not "untested" — it is absent. It compiles, it is reviewed, it is counted in ported-function totals, and
it can never run. Every one of them is either a wiring gap (the caller was never ported) or a leftover (the Python helper
had no caller either).

## What to do with the list

Not delete. The project rule is wire or report: a dead ported helper usually means the function that should call it was
never ported, or that the caller dispatches by name string and the string is spelled differently. The list is the worklist
for that decision, file by file, biggest first.

`run.c` (92), `model_metadata.c` (34), `usage_tracking_flow.c` (27), `doctor_helpers.c` (22),
`chat_completion_helpers_flow.c` (21) account for a third of it.
