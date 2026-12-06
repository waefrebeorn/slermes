"""twin for tools/approval.py:_strip_shell_comments (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/approval_smart.py"
    PY_FN = "_strip_shell_comments"
    C_FN = "_strip_shell_comments"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
