"""twin for agent/model_metadata.py:_context_cache_key (2 args)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_context_cache_key"
    C_FN = "mm_context_cache_key"

    def call(self, inp, inputs, idx=0):
        case = json.loads(inp) if isinstance(inp, str) else inp
        return self._mod._context_cache_key(case["model"], case["base_url"])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
