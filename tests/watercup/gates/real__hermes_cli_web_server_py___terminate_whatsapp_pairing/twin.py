"""twin for hermes_cli/web_server.py:_terminate_whatsapp_pairing (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/messaging.py"
    PY_FN = "_terminate_whatsapp_pairing"
    C_FN = "_terminate_whatsapp_pairing"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
