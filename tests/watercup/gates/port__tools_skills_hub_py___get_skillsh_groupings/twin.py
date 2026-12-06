"""twin for tools/skills_hub.py:_get_skillsh_groupings (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_github.py"
    PY_FN = "_get_skillsh_groupings"
    C_FN = "sh_get_skillsh_groupings"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
