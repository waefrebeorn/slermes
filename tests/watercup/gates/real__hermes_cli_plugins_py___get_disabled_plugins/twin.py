"""twin for hermes_cli/plugins.py:_get_disabled_plugins (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/plugins_discovery.py"
    PY_FN = "_get_disabled_plugins"
    C_FN = "_get_disabled_plugins"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
