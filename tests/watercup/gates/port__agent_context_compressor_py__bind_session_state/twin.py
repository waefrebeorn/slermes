"""twin for agent/context_compressor.py:bind_session_state."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "bind_session_state"
    C_FN = "cc_flow_bind_session_state"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        obj._session_db = fx.get("db") if fx.get("same_store") else (fx.get("cur_db") or "")
        obj._persistence = fx.get("cur_persistence") or ""
        obj._session_id = fx.get("cur_sid") or ""
        obj._ineffective_compression_count = 7
        obj._consecutive_timeout_failures = 3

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
        obj.get_active_compression_failure_cooldown = _noop
        for _n in ("_load_fallback_compression_streak",
                   "_load_ineffective_compression_count",
                   "_load_anti_thrash_recovery_deadline",
                   "_load_fallback_probe_at",
                   "_load_consecutive_overload_aborts",
                   "_load_proactive_prune_rearm_tokens"):
            setattr(obj, _n, _noop)
        obj.bind_session_state(fx.get("db"), fx.get("session_id") or "",
                               persistence=fx.get("persistence"))
        return "%s|%s|%s|%s|%s|%s" % (
            obj._session_id,
            obj._session_db if obj._session_db else "null",
            obj._persistence if obj._persistence else "null",
            "present" if (prep is not None and not prep.discarded) else "absent",
            obj._ineffective_compression_count,
            obj._consecutive_timeout_failures)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
