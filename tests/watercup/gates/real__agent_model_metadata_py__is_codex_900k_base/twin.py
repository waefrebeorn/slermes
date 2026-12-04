"""twin for agent/model_metadata.py:is_codex_900k_base (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "is_codex_900k_base"
    C_FN = "is_codex_900k_base"

    def call(self, inp, inputs, idx=0):
        return "True" if self._mod.is_codex_900k_base(inp) else "False"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
