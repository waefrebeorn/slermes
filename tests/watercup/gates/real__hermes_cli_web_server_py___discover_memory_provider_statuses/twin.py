"""twin for hermes_cli/web_server.py:_discover_memory_provider_statuses (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_memory.py"
    PY_FN = "_discover_memory_provider_statuses"
    C_FN = "_discover_memory_provider_statuses"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
