"""twin for hermes_cli/plugins_cmd.py:_discover_context_engines (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_cmd_toggle.py"
    PY_FN = "_discover_context_engines"
    C_FN = "_discover_context_engines"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
