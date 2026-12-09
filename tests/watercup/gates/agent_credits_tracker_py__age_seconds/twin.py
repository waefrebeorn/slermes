"""twin for agent/credits_tracker.py:CreditsState.age_seconds (time seam faked)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credits_tracker.py"
    PY_FN = "age_seconds"
    C_FN = "credits_age_seconds"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _types
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credits_tracker")
        old = mod.time
        mod.time = _types.SimpleNamespace(time=lambda: fx.get("now") or 0.0)
        try:
            st = mod.CreditsState(captured_at=fx.get("captured_at") or 0.0)
            return str(st.age_seconds)
        finally:
            mod.time = old

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
