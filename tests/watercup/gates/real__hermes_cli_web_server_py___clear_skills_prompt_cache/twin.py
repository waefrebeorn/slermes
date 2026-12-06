"""twin for hermes_cli/web_server.py:_clear_skills_prompt_cache (thin: shared runtime, cross-OS)."""
from watercup_twin_runtime import TwinBase



class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/skills.py"
    PY_FN = "_clear_skills_prompt_cache"
    C_FN = "_clear_skills_prompt_cache"

    def norm(self, c, result):
        c.valstr(str(result))


_t = _Twin()
trace = _t.trace
run = _t.run
