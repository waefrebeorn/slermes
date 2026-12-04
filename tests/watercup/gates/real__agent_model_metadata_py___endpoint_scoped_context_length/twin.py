"""twin for agent/model_metadata.py:_endpoint_scoped_context_length."""
import json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_endpoint_scoped_context_length"
    C_FN = "mm_endpoint_scoped_context_length"

    def call(self, inp, inputs, idx=0):
        spec = json.loads(inp)
        ctx = self._mod._endpoint_scoped_context_length(spec.get("model", ""), spec.get("base_url", ""))
        return "NONE" if ctx is None else str(ctx)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
