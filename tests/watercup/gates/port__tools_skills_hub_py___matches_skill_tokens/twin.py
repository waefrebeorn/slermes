"""twin for tools/skills_hub.py:_matches_skill_tokens (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "tools/skills_hub_skillssh.py"
    PY_FN = "_matches_skill_tokens"
    C_FN = "sh_matches_skill_tokens"

    def norm(self, c, result):
        c.valstr("true" if result else "false")


_t = _Twin()
trace = _t.trace
run = _t.run
