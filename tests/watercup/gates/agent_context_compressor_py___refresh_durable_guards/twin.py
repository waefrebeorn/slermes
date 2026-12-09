"""twin for agent/context_compressor.py:_refresh_durable_guards."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_refresh_durable_guards"
    C_FN = "cc_flow_refresh_durable_guards"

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
        obj._ineffective_compression_count = fx.get("ineffective") or 0
        obj._cooldown_persist_failed = False
        obj._session_id = "s1"

        def _refresh_cooldown(refresh=False):
            if fx.get("raise_cooldown"):
                raise RuntimeError("cooldown refresh failed")
            store = fx.get("store")
            remaining = (store or {}).get("remaining_seconds") or 0.0
            if remaining and remaining > 0:
                if store.get("error") == "session hygiene compression timed out":
                    obj._summary_failure_cooldown_until = 0.0
                    obj._last_summary_error = None
                    return None
                obj._summary_failure_cooldown_until = now + remaining
                obj._last_summary_error = store.get("error")
                return {"cooldown_until": store.get("cooldown_until") or 0.0,
                        "remaining_seconds": remaining,
                        "error": store.get("error")}
            obj._summary_failure_cooldown_until = 0.0
            obj._last_summary_error = None
            return None

        def _load_ineff():
            if fx.get("raise_load"):
                raise RuntimeError("load failed")
            obj._ineffective_compression_count = fx.get("load_count") or 0

        obj.get_active_compression_failure_cooldown = _refresh_cooldown
        obj._load_ineffective_compression_count = _load_ineff
        obj._refresh_durable_guards()
        flag = "set" if obj._summary_failure_cooldown_until > now else "clear"
        return "%s|%s|%s" % (flag, obj._last_summary_error or "null",
                             obj._ineffective_compression_count)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
