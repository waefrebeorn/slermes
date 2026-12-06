"""twin for hermes_cli/web_server.py:set_dashboard_font (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/dashboard_ui.py"
    PY_FN = "set_dashboard_font"
    C_FN = "ws_theme_font_choice_allowed"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
