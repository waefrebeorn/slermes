"""twin for session_rules/turns.py:_is_multimodal_tool_result."""
import json as _j
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "session_rules/turns.py"
    PY_FN = "_is_multimodal_tool_result"
    C_FN = "st_is_multimodal_tool_result_json"

    def call(self, inp, inputs, idx=0):
        return self._fn(_j.loads(inp))

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
