"""twin for hermes_cli/web_server.py:rescan_dashboard_plugins (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/dashboard_ui.py"
    PY_FN = "rescan_dashboard_plugins"
    C_FN = "rescan_dashboard_plugins"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
