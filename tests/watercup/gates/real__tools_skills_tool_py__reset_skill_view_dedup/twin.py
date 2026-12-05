"""twin for tools/skills_tool.py:reset_skill_view_dedup (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_tool_dedup.py"
    PY_FN = "reset_skill_view_dedup"
    C_FN = "skillstool_reset_skill_view_dedup"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
