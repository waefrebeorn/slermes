"""twin for agent/subscription_view.py:_coalesce."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/subscription_view.py"
    PY_FN = "_coalesce"
    C_FN = "sv_coalesce_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.subscription_view")
        return str(mod._coalesce(*(fx.get("vals") or [])))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
