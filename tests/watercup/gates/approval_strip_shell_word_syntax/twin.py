"""twin for tools/approval.py:_strip_shell_word_syntax (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/patterns.py"
    PY_FN = "_strip_shell_word_syntax"
    C_FN = "_strip_shell_word_syntax"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
