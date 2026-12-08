"""twin: _responses_tools."""
import json as _j
from watercup_twin_runtime import TwinBase
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_responses_tools"
    C_FN = "responses_tools"
    NORM_NONE = True
    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))
    def norm(self, c, result):
        c.valstr("null" if result is None else _j.dumps(result, separators=(",", ":")))
_t = _Twin(); trace = _t.trace; run = _t.run
