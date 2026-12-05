"""twin for hermes_cli/main.py:cmd_whatsapp_cloud (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main_platform_setup.py"
    PY_FN = "cmd_whatsapp_cloud"
    C_FN = "main_cmd_whatsapp_cloud"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
