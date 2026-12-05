"""twin for hermes_cli/plugins_cmd.py:dashboard_update_user_plugin (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd_update.py"
    PY_FN = "dashboard_update_user_plugin"
    C_FN = "pcmd_dashboard_update_user_plugin"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
