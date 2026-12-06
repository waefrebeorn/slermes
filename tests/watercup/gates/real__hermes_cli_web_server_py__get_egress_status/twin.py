"""twin for hermes_cli/web_server.py:get_egress_status (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/config_env.py"
    PY_FN = "get_egress_status"
    C_FN = "get_egress_status"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
