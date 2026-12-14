"""twin for tools/skill_manager_tool.py:_background_review_read_before_write_guard (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skill_manager_guards.py"
    PY_FN = "_background_review_read_before_write_guard"
    C_FN = "smt_u_background_review_read_before_write_guard"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
