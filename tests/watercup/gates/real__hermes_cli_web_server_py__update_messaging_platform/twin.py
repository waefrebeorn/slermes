"""twin for hermes_cli/web_server.py:update_messaging_platform (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/messaging.py"
    PY_FN = "update_messaging_platform"
    C_FN = "update_messaging_platform"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
