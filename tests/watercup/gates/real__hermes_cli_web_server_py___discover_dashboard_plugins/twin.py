"""twin for hermes_cli/web_server.py:_discover_dashboard_plugins (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_dashboard.py"
    PY_FN = "_discover_dashboard_plugins"
    C_FN = "_discover_dashboard_plugins"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
