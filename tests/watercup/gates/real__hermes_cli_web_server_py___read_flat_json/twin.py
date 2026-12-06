"""twin for hermes_cli/web_server.py:_read_flat_json (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/memory_providers.py"
    PY_FN = "_read_flat_json"
    C_FN = "_read_flat_json"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
