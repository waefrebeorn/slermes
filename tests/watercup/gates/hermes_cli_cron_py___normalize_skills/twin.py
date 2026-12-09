'''twin for hermes_cli/cron.py:_normalize_skills.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/cron.py"
    PY_FN = "_normalize_skills"
    C_FN = "w12_clicronli_42411f_normalize_skills"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.cron")
        single = fx.get("single")
        skills = fx.get("skills")
        r = mod._normalize_skills(single, skills)
        return "null" if r is None else ",".join(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
