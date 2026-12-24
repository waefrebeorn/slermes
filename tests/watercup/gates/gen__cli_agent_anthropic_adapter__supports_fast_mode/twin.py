"""generated twin (rebuild) for agent/anthropic_adapter.py:_supports_fast_mode"""
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/anthropic_adapter.py"
    PY_FN = "_supports_fast_mode"
    C_FN = "cli_agent_anthropic_adapter__supports_fast_mode"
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
