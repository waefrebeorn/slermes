"""twin for gateway/platforms/yuanbao.py:use (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_auth/listener_client.py"
    PY_FN = "use"
    C_FN = "yb2_mw_use"

    def norm(self, c, result):
        c.valstr(str(int(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
