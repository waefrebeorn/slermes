"""twin for tools/bot_mode_dm.py:_handle (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "bots/dm_delivery.py"
    PY_FN = "_handle"
    C_FN = "_handle"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
