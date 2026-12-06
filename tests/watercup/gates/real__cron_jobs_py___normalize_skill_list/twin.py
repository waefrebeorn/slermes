import json
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/jobs.py"
    PY_FN = "_normalize_skill_list"
    C_FN = "cronjobs_normalize_skill_list"

    def call(self, inp, inputs, idx=0):
        skill_s, skills_s = inp.split("|", 1)
        skill = None if skill_s == "null" else json.loads(skill_s)
        skills = json.loads(skills_s)
        return json.dumps(self._fn(skill, skills))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
