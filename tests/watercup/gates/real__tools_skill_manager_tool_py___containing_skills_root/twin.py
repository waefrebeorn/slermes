"""twin for tools/skill_manager_tool.py:_containing_skills_root (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skill_manager_guards.py"
    PY_FN = "_containing_skills_root"
    C_FN = "_containing_skills_root"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
