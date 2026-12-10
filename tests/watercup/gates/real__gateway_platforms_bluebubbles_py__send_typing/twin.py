"""twin for gateway/platforms/bluebubbles.py:send_typing (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/bluebubbles/adapter.py"
    PY_FN = "send_typing"
    C_FN = "send_typing"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
