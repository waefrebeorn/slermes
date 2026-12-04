"""twin for agent/model_metadata.py:_model_name_suggests_minimax (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_model_name_suggests_minimax"
    C_FN = "mm_model_name_suggests_minimax"

    def call(self, inp, inputs, idx=0):
        return "True" if self._mod._model_name_suggests_minimax(inp) else "False"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
