"""generated twin (gen2 seam) for hermes_cli/dashboard_auth/middleware.py:_safe_next_target"""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/middleware.py"
    PY_FN = "_safe_next_target"
    C_FN = "da_safe_next_target_json"
    def call(self, inp, inputs, idx=0):
        fx = _j.loads(inp)
        if not isinstance(fx, dict): return "null"
        try:
            r = self._fn(**fx)
        except TypeError:
            r = self._fn(*fx.values())
        if isinstance(r, bool): return "true" if r else "false"
        if r is None: return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
