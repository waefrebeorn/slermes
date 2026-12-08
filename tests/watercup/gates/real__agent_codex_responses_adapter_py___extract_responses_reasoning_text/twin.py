"""twin: _extract_responses_reasoning_text."""
import json as _j
from types import SimpleNamespace as _NS
from watercup_twin_runtime import TwinBase
def _ns(v):
    if isinstance(v, dict): return _NS(**{k: _ns(x) for k, x in v.items()})
    if isinstance(v, list): return [_ns(x) for x in v]
    return v
class _Twin(TwinBase):
    PY_MODULE = "agent/codex_responses_adapter.py"; PY_FN = "_extract_responses_reasoning_text"
    C_FN = "extract_responses_reasoning_text"
    def call(self, inp, inputs, idx=0):
        return self._fn(_ns(_j.loads(inp)))
    def norm(self, c, result):
        c.valstr(str(result))
_t = _Twin(); trace = _t.trace; run = _t.run
