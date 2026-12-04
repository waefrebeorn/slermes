"""twin for agent/model_metadata.py:_context_length_from_model_payload (1 dict arg)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_context_length_from_model_payload"
    C_FN = "mm_context_length_from_model_payload"

    def call(self, inp, inputs, idx=0):
        payload = json.loads(inp) if isinstance(inp, str) else inp
        r = self._mod._context_length_from_model_payload(payload)
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
