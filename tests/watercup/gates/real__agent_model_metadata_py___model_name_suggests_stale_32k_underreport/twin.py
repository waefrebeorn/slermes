"""twin for agent/model_metadata.py:_model_name_suggests_stale_32k_underreport (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_model_name_suggests_stale_32k_underreport"
    C_FN = "mm_model_name_suggests_stale_32k_underreport"

    def call(self, inp, inputs, idx=0):
        return "true" if self._mod._model_name_suggests_stale_32k_underreport(inp) else "false"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
