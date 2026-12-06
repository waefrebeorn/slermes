"""twin for tools/skills_hub.py:_find_skill_in_repo_tree (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_github.py"
    PY_FN = "_find_skill_in_repo_tree"
    C_FN = "github_source_find_skill_in_repo_tree"

    def norm(self, c, result):
        c.valstr(result if isinstance(result, str) else ("" if result is None else str(result)))


_t = _Twin()
trace = _t.trace
run = _t.run
