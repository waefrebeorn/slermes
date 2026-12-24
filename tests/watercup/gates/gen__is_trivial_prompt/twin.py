"""generated twin (rebuild) for agent/memory_provider.py:is_trivial_prompt"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/memory_provider.py"
    PY_FN = "is_trivial_prompt"
    C_FN = "is_trivial_prompt"
    def call(self, inp, inputs, idx=0):
        import json as _j
        try:
            v = _j.loads(inp)
        except Exception:
            v = inp
        r = self._fn(v)
        if isinstance(r, bool):
            return "true" if r else "false"
        return str(r)
    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))
_t = _Twin()
trace = _t.trace
run = _t.run
