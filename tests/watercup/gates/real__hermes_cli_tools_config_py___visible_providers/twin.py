"""twin for hermes_cli/tools_config.py:_visible_providers (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config_providers.py"
    PY_FN = "_visible_providers"
    C_FN = "_visible_providers"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
