"""twin for hermes_cli/web_server.py:_render_active_theme_bootstrap_css (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_dashboard.py"
    PY_FN = "_render_active_theme_bootstrap_css"
    C_FN = "ws_theme_render_bootstrap_css"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
