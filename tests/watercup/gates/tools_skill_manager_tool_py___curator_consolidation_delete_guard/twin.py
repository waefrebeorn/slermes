"""twin for tools/skill_manager_tool.py:_curator_consolidation_delete_guard (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skill_manager_guards.py"
    PY_FN = "_curator_consolidation_delete_guard"
    C_FN = "smt_u_curator_consolidation_delete_guard"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
