"""twin for tools/file_tools.py:_authoritative_workspace_root (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/workspace_paths.py"
    PY_FN = "_authoritative_workspace_root"
    C_FN = "_authoritative_workspace_root"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
