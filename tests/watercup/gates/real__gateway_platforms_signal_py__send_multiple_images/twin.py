"""twin for gateway/platforms/signal.py:send_multiple_images (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/signal/adapter.py"
    PY_FN = "send_multiple_images"
    C_FN = "send_multiple_images"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
