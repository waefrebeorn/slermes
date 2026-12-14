"""twin for tools/file_tools.py:_registered_task_cwd_override (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "terminal_backends/workspace_paths.py"
    PY_FN = "_registered_task_cwd_override"
    C_FN = "file_tools_registered_task_cwd_override"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
