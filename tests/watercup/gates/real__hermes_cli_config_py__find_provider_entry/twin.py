"""twin for hermes_cli/config.py:find_provider_entry (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/config_providers.py"
    PY_FN = "find_provider_entry"
    C_FN = "find_provider_entry"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
