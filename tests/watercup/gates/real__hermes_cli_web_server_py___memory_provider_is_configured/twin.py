"""twin for hermes_cli/web_server.py:_memory_provider_is_configured (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_memory.py"
    PY_FN = "_memory_provider_is_configured"
    C_FN = "_memory_provider_is_configured"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
