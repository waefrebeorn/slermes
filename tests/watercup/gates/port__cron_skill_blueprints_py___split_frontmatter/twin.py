'''twin for cron/skill_blueprints.py:_split_frontmatter.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "cron/skill_blueprints.py"
    PY_FN = "_split_frontmatter"
    C_FN = "sb_split_frontmatter_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("cron.skill_blueprints")
        r = mod._split_frontmatter(fx.get("text"))
        return "null" if r is None else _json.dumps(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
