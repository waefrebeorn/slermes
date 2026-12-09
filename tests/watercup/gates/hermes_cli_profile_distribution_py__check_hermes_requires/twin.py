'''twin for hermes_cli/profile_distribution.py:check_hermes_requires.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/profile_distribution.py"
    PY_FN = "check_hermes_requires"
    C_FN = "pd_check_requires_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.profile_distribution")
        try:
            mod.check_hermes_requires(fx.get("spec") or "", fx.get("current_version") or "")
            return "ok"
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
