"""twin for gateway/platforms/bluebubbles.py:send_video (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/bluebubbles/adapter.py"
    PY_FN = "send_video"
    C_FN = "send_video"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
