"""twin for hermes_cli/dashboard_auth/middleware.py:_client_ip (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "plugins/platforms/a2a/adapter.py"
    PY_FN = "_client_ip"
    C_FN = "_client_ip"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
