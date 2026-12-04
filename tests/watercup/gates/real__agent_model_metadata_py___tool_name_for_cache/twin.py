"""twin for agent/model_metadata.py:_tool_name_for_cache."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_tool_name_for_cache"
    C_FN = "mm_tool_name_for_cache"

    def call(self, inp, inputs, idx=0):
        return self._mod._tool_name_for_cache(json.loads(inp))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
