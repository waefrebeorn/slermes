"""twin for gateway/platforms/qqbot/adapter.py:_send_chunk (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/telegram/telegram_album.py"
    PY_FN = "_send_chunk"
    C_FN = "qqbot_u_send_chunk"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
