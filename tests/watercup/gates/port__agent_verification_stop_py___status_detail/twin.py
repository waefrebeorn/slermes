'''twin for agent/verification_stop.py:_status_detail.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/verification_stop.py"
    PY_FN = "_status_detail"
    C_FN = "vs_status_detail_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.verification_stop")
        return mod._status_detail(fx.get("status") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
