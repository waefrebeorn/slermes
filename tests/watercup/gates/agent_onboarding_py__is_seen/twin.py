"""twin for agent/onboarding.py:is_seen."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/onboarding.py"
    PY_FN = "is_seen"
    C_FN = "obd_is_seen_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.onboarding")
        return "true" if mod.is_seen(fx.get("config") or {}, fx.get("flag")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
