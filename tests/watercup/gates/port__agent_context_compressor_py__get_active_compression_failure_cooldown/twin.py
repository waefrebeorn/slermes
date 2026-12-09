"""twin for agent/context_compressor.py:get_active_compression_failure_cooldown."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "get_active_compression_failure_cooldown"
    C_FN = "cc_flow_get_active_compression_failure_cooldown"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.context_compressor")
        obj = mod.ContextCompressor.__new__(mod.ContextCompressor)
        now = _time.monotonic()
        obj._summary_failure_cooldown_until = (
            now + fx["local_in"] if fx.get("local_in") is not None else 0.0)
        obj._last_summary_error = fx.get("error")
        obj._cooldown_persist_failed = bool(fx.get("persist_failed"))
        obj._session_id = fx.get("session_id") or ""
        obj._last_cooldown_refresh_was_authoritative = "unset"
        obj.quiet_mode = True
        obj._store_interface = lambda: None

        class _DB:
            def get_compression_failure_cooldown(self, sid):
                if fx.get("raise"):
                    raise RuntimeError("db down")
                return fx.get("store")

        obj._session_db = _DB()
        r = obj.get_active_compression_failure_cooldown(refresh=bool(fx.get("refresh")))
        flag = "set" if obj._summary_failure_cooldown_until > now else "clear"
        if r is None:
            return "null|%s" % flag
        return "%.0f|%.0f|%s|%s" % (
            (r.get("cooldown_until") or 0.0) - _time.time(), r.get("remaining_seconds") or 0.0,
            r.get("error") if r.get("error") else "null", flag)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
