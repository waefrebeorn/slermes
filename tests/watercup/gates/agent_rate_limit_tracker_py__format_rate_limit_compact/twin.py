"""twin for agent/rate_limit_tracker.py:format_rate_limit_compact."""
from watercup_twin_runtime import TwinBase

def _state(mod, fx):
    st = fx.get("state") or {}
    def bk(b):
        b = b or {}
        return mod.RateLimitBucket(limit=b.get("limit") or 0, remaining=b.get("remaining") or 0,
                                   reset_seconds=b.get("reset_seconds") or 0.0,
                                   captured_at=b.get("captured_at") or 0.0)
    return mod.RateLimitState(
        requests_min=bk(st.get("requests_min")), requests_hour=bk(st.get("requests_hour")),
        tokens_min=bk(st.get("tokens_min")), tokens_hour=bk(st.get("tokens_hour")),
        captured_at=st.get("captured_at") or 0.0, provider=st.get("provider") or "")


def _patch_time(mod, now):
    import types as _t
    old = mod.time
    mod.time = _t.SimpleNamespace(time=lambda: now)
    return old


class _Twin(TwinBase):
    PY_MODULE = "agent/rate_limit_tracker.py"
    PY_FN = "format_rate_limit_compact"
    C_FN = "rt_format_compact_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.rate_limit_tracker")
        old = _patch_time(mod, fx.get("now") or 0.0)
        try:
            return mod.format_rate_limit_compact(_state(mod, fx))
        finally:
            mod.time = old

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
