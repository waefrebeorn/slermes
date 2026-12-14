"""twin for session_rules/turns.py:_multimodal_text_summary."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "session_rules/turns.py"
    PY_FN = "_multimodal_text_summary"
    C_FN = "st_multimodal_text_summary_json"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr(_j.dumps(result))


_t = _Twin()
trace = _t.trace
run = _t.run
