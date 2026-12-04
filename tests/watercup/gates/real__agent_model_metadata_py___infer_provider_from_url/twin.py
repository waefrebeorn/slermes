"""twin for agent/model_metadata.py:_infer_provider_from_url (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_infer_provider_from_url"
    C_FN = "mm_infer_provider_from_url"

    def call(self, inp, inputs, idx=0):
        r = self._mod._infer_provider_from_url(inp)
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
