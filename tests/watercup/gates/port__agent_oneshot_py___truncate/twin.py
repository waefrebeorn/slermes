'''twin for agent/oneshot.py:_truncate.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/oneshot.py"
    PY_FN = "_truncate"
    C_FN = "os_truncate_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.oneshot")
        return mod._truncate(fx.get("text"), fx.get("limit") or 0)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
