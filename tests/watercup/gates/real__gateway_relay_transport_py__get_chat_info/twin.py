"""twin for gateway/relay/transport.py:get_chat_info -- rewired 2026-12-13; the harness was a gap sentinel."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/relay/transport.py"
    PY_FN = "get_chat_info"
    C_FN = "rtr_get_chat_info"

    def norm(self, c, result):
        c.valstr("" if result is None else str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
