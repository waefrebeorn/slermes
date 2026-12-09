"""twin for gateway/platforms/whatsapp_common.py:format_message (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/google_chat/cards.py"
    PY_FN = "format_message"
    C_FN = "format_message"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
