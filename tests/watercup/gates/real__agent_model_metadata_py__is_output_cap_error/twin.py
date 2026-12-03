"""twin for agent/model_metadata.py:is_output_cap_error."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "is_output_cap_error"
    C_FN = "mm_cap_is_output_cap_error"

    def call(self, inp, inputs, idx=0):
        return self._fn(inp)

    def norm(self, c, result):
        c.valstr("True" if result else "False")


_t = _Twin()
trace = _t.trace
run = _t.run
