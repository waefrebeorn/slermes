"""twin for hermes_cli/tools_config.py:web_provider_capabilities (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/tools_config_providers.py"
    PY_FN = "web_provider_capabilities"
    C_FN = "web_provider_capabilities"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
