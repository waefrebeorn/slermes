"""twin for hermes_cli/web_server.py:_restart_gateway_after_whatsapp_onboarding (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_messaging.py"
    PY_FN = "_restart_gateway_after_whatsapp_onboarding"
    C_FN = "_restart_gateway_after_whatsapp_onboarding"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
