"""twin for agent/rate_limit_tracker.py:remaining_seconds_now."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/rate_limit_tracker.py"
    PY_FN = "remaining_seconds_now"
    C_FN = "rt_remaining_seconds_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _t
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.rate_limit_tracker")
        bfx = fx.get("bucket") or {}
        b = mod.RateLimitBucket(limit=bfx.get("limit") or 0, remaining=bfx.get("remaining") or 0,
                                reset_seconds=bfx.get("reset_seconds") or 0.0,
                                captured_at=bfx.get("captured_at") or 0.0)
        old = mod.time
        mod.time = _t.SimpleNamespace(time=lambda: fx.get("now") or 0.0)
        try:
            return repr(float(b.remaining_seconds_now))
        finally:
            mod.time = old
    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
