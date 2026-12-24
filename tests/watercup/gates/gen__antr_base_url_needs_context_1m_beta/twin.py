"""generated twin (rebuild) for agent/anthropic_endpoints.py:_base_url_needs_context_1m_beta"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/anthropic_endpoints.py"
    PY_FN = "_base_url_needs_context_1m_beta"
    C_FN = "antr_base_url_needs_context_1m_beta"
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
