'''twin for gateway/readiness.py:_check.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/readiness.py"
    PY_FN = "_check"
    C_FN = "rdy_check_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.readiness")
        return _json.dumps(mod._check(fx.get("status") or "", fx.get("detail"), **(fx.get("extra") or {})))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
