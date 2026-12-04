"""twin for agent/model_metadata.py:_lmstudio_server_root (1 str arg)."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_lmstudio_server_root"
    C_FN = "mm_lmstudio_server_root"

    def call(self, inp, inputs, idx=0):
        r = self._mod._lmstudio_server_root(inp)
        return "" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
