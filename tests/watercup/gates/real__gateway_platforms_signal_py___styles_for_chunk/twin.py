"""twin for gateway/platforms/signal.py:_styles_for_chunk (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/adapter.py"
    PY_FN = "_styles_for_chunk"
    C_FN = "_styles_for_chunk"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
