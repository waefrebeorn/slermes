"""generated twin (gen2 seam) for hermes_cli/auth.py:nous_token_has_billing_scope"""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "nous_token_has_billing_scope"
    C_FN = "auth_nous_billing_scope_json"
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
