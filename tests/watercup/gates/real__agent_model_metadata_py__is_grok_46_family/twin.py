"""twin for agent/model_metadata.py:is_grok_46_family (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "is_grok_46_family"
    C_FN = "mm_is_grok_46_family"

    def call(self, inp, inputs, idx=0):
        return "true" if self._mod.is_grok_46_family(inp) else "false"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
