"""twin for hermes_cli/web_server.py:list_managed_files (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/files.py"
    PY_FN = "list_managed_files"
    C_FN = "list_managed_files"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
