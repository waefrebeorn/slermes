"""twin for tools/skills_hub.py:_referenced_support_paths (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_models.py"
    PY_FN = "_referenced_support_paths"
    C_FN = "tools_skills_hub_u_referenced_support_paths"

    def norm(self, c, result):
        c.valstr(str(int(result)) if isinstance(result, (int, bool)) and not isinstance(result, str) else ("0" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
