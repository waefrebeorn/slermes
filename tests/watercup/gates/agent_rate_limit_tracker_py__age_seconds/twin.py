"""twin for agent/rate_limit_tracker.py:age_seconds."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/rate_limit_tracker.py"
    PY_FN = "age_seconds"
    C_FN = "rt_age_seconds_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _t
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.rate_limit_tracker")
        st = mod.RateLimitState(captured_at=fx.get("captured_at") or 0.0)
        old = mod.time
        mod.time = _t.SimpleNamespace(time=lambda: fx.get("now") or 0.0)
        try:
            return repr(float(st.age_seconds))
        finally:
            mod.time = old
    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
