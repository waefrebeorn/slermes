'''twin for hermes_cli/projects_db.py:normalize_slug.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/projects_db.py"
    PY_FN = "normalize_slug"
    C_FN = "pdb36_normalize_slug_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.projects_db")
        try:
            _r = mod.normalize_slug(fx.get("slug"))
            return "null" if _r is None else _r
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
