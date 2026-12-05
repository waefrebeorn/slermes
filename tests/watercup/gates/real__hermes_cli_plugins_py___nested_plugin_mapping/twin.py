"""twin for hermes_cli/plugins.py:_nested_plugin_mapping (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_state.py"
    PY_FN = "_nested_plugin_mapping"
    C_FN = "_nested_plugin_mapping"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
