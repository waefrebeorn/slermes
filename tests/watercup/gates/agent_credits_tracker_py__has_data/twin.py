"""twin for agent/credits_tracker.py:CreditsState.has_data."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/credits_tracker.py"
    PY_FN = "has_data"
    C_FN = "credits_has_data"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.credits_tracker")
        st = mod.CreditsState(captured_at=fx.get("captured_at") or 0.0)
        return "true" if st.has_data else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
