"""twin for hermes_cli/web_server.py:_flat_json_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/memory_providers.py"
    PY_FN = "_flat_json_path"
    C_FN = "_flat_json_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
