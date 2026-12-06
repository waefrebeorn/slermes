"""twin for hermes_cli/web_server.py:_validate_plugin_name (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/dashboard_ui.py"
    PY_FN = "_validate_plugin_name"
    C_FN = "web_validate_plugin_name"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
