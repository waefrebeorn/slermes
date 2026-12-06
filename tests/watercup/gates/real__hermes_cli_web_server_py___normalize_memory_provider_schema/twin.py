"""twin for hermes_cli/web_server.py:_normalize_memory_provider_schema (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_server_memory.py"
    PY_FN = "_normalize_memory_provider_schema"
    C_FN = "_normalize_memory_provider_schema"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
