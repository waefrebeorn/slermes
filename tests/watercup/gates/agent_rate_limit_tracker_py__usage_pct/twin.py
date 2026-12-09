"""twin for agent/rate_limit_tracker.py:usage_pct."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/rate_limit_tracker.py"
    PY_FN = "usage_pct"
    C_FN = "rt_usage_pct_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.rate_limit_tracker")
        bfx = fx.get("bucket") or {}
        b = mod.RateLimitBucket(limit=bfx.get("limit") or 0, remaining=bfx.get("remaining") or 0)
        return repr(float(b.usage_pct))
    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
