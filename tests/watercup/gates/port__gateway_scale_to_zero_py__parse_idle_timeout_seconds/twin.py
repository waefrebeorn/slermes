'''twin for gateway/scale_to_zero.py:parse_idle_timeout_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/scale_to_zero.py"
    PY_FN = "parse_idle_timeout_seconds"
    C_FN = "stz_parse_idle_timeout_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.scale_to_zero")
        return repr(mod.parse_idle_timeout_seconds(fx.get("cfg_value")))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
