"""twin for tools/approval.py:_home_prefix_fold_regex (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "approval/detection/home_fold.py"
    PY_FN = "_home_prefix_fold_regex"
    C_FN = "_home_prefix_fold_regex"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
