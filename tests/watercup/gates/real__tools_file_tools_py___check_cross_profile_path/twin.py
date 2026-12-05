"""twin for tools/file_tools.py:_check_cross_profile_path (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/file_tools_write_guards.py"
    PY_FN = "_check_cross_profile_path"
    C_FN = "_check_cross_profile_path"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
