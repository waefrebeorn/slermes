"""twin for hermes_cli/web_server.py:_normalize_whatsapp_onboarding_mode (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/messaging.py"
    PY_FN = "_normalize_whatsapp_onboarding_mode"
    C_FN = "_normalize_whatsapp_onboarding_mode"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
