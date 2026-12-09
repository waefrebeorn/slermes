'''twin for gateway/memory_status.py:classify_pressure.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/memory_status.py"
    PY_FN = "classify_pressure"
    C_FN = "gms_classify_pressure_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.memory_status")
        return mod.classify_pressure(fx.get("available_kib"), fx.get("total_kib"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
