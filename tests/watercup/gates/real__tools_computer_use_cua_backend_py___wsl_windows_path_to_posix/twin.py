"""twin for tools/computer_use/cua_backend.py:_wsl_windows_path_to_posix (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend_driver.py"
    PY_FN = "_wsl_windows_path_to_posix"
    C_FN = "_wsl_windows_path_to_posix"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
