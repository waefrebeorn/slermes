"""twin for agent/model_metadata.py:_count_image_tokens (2 positional args)."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_count_image_tokens"
    C_FN = "mmd_count_image_tokens"

    def call(self, inp, inputs, idx=0):
        case = json.loads(inp) if isinstance(inp, str) else inp
        return self._mod._count_image_tokens(case["msg"], case["cost_per_image"])

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
