"""twin for agent/context_compressor.py:on_session_end."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "on_session_end"
    C_FN = "cc_flow_on_session_end"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj._session_id = fx.get("session_id") or ""
        obj._ineffective_compression_count = 5
        obj._consecutive_timeout_failures = 2
        obj._summary_failure_cooldown_until = 12345.0
        obj._fallback_compression_streak = fx.get("streak") if fx.get("streak") is not None else 3
        obj._last_compression_savings_pct = 42.0
        obj._previous_summary = "old"
        obj._structural_no_op_backoff_until = 999.0
        obj._verify_compaction_cleared_threshold = False
        obj._consecutive_overload_aborts = 4
        obj._last_summary_error = "boom"
        obj._last_aux_model_failure_error = None
        obj._last_aux_model_failure_model = None
        obj._last_aux_resolved_model = None
        obj._consecutive_truncation_failures = 1
        obj._last_summary_overload_degraded = True
        obj._last_summary_dropped_count = 2
        obj._last_summary_fallback_used = True
        obj._last_feasibility_skip = True
        obj._anti_thrash_recovery_deadline = 5.0
        obj._structural_no_op_len = 9
        obj._prellm_skip_count = 1
        obj._fallback_probe_at = 5.0
        obj._last_compression_made_progress = True
        obj._cooldown_persist_failed = True
        obj._last_compress_aborted = True
        obj._last_compress_refused_would_grow = True
        obj._context_probed = True
        obj._context_probe_persistable = True
        obj.last_real_prompt_tokens = 10
        obj.last_compression_rough_tokens = 10
        obj.awaiting_real_usage_after_compression = True
        obj._provider_omits_usage = True
        obj._last_compression_telemetry = {}
        obj._active_compression_telemetry = {}
        obj._compression_telemetry_seed = {}
        obj._summary_has_user_turn = True
        obj.quiet_mode = True
        writes = [[]]

        class _Prep:
            def __init__(self):
                self.discarded = False

            def discard(self, reason):
                self.discarded = True

        prep = _Prep() if fx.get("prepared") else None
        obj.prepared_compaction = prep

        def _noop(*a, **k):
            return None

        obj._reset_proactive_prune_rearm = _noop
        obj._reset_consecutive_overload_aborts = lambda: (
            setattr(obj, "_consecutive_overload_aborts", 0),
            obj._persist_consecutive_overload_aborts())[1]
        obj._session_db = None
        obj._persistence = None

        class _DB:
            def set_compression_fallback_streak(self, sid, value):
                writes[0].append(("set_compression_fallback_streak", value))

            def set_compression_overload_streak(self, sid, value):
                writes[0].append(("set_compression_overload_streak", value))

            def clear_compression_failure_cooldown(self, sid):
                writes[0].append(("clear_compression_failure_cooldown", None))

        obj._session_db = _DB()
        if "on_session_end" == "_clear_compression_failure_cooldown":
            obj._compression_cancelled = lambda: bool(fx.get("cancelled"))
        obj.on_session_end(fx.get("session_id") or "", [])
        return "%s|%s|%s|%s|%s|%s|%s|%s" % (
            obj._ineffective_compression_count, obj._consecutive_timeout_failures,
            int(obj._summary_failure_cooldown_until), obj._fallback_compression_streak,
            int(obj._last_compression_savings_pct),
            "present" if (prep is not None and not prep.discarded) else "absent",
            "null" if obj._previous_summary is None else "set",
            "discarded" if (prep is not None and prep.discarded) else "kept")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
