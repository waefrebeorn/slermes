"""twin for agent/model_metadata.py:_extract_flat_context_length (1 dict arg)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_extract_flat_context_length"
    C_FN = "mm_extract_flat_context_length"

    def call(self, inp, inputs, idx=0):
        payload = json.loads(inp) if isinstance(inp, str) else inp
        r = self._mod._extract_flat_context_length(payload) if isinstance(payload, dict) else None
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
