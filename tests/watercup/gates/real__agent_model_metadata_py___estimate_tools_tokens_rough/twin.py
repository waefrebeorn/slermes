"""twin for agent/model_metadata.py:_estimate_tools_tokens_rough (tool list as JSON)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_estimate_tools_tokens_rough"
    C_FN = "mm_estimate_tools_tokens_rough_json"

    def call(self, inp, inputs, idx=0):
        tools = json.loads(inp) if inp else []
        return str(self._mod._estimate_tools_tokens_rough(tools))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
