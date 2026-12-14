"""twin for tools/approval.py:_check_sudo_stdin_guard (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/patterns.py"
    PY_FN = "_check_sudo_stdin_guard"
    C_FN = "_check_sudo_stdin_guard"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
