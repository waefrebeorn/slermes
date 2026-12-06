"""twin for tools/skill_manager_tool.py:mark_background_review_skill_read (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skill_manager_guards.py"
    PY_FN = "mark_background_review_skill_read"
    C_FN = "smt_mark_background_review_skill_read"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
