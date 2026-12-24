"""generated twin (rebuild) for agent/anthropic_credentials.py:_is_oauth_token"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "_is_oauth_token"
    C_FN = "antr_is_oauth_token"
    def call(self, inp, inputs, idx=0):
        import json as _j
        try:
            v = _j.loads(inp)
        except Exception:
            v = inp
        r = self._fn(v)
        if isinstance(r, bool):
            return "true" if r else "false"
        if r is None:
            return "null"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
