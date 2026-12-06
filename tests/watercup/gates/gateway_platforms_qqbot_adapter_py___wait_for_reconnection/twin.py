"""twin for gateway/platforms/qqbot/adapter.py:_wait_for_reconnection (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/telegram/telegram_replacement.py"
    PY_FN = "_wait_for_reconnection"
    C_FN = "qqbot_u_wait_for_reconnection"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
