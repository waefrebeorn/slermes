"""twin for agent/model_metadata.py:parse_available_output_tokens_from_error (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "parse_available_output_tokens_from_error"
    C_FN = "parse_available_output_tokens_from_error"

    def call(self, inp, inputs, idx=0):
        r = self._mod.parse_available_output_tokens_from_error(inp)
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
