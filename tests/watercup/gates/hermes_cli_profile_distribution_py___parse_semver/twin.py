'''twin for hermes_cli/profile_distribution.py:_parse_semver.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/profile_distribution.py"
    PY_FN = "_parse_semver"
    C_FN = "pd_parse_semver_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.profile_distribution")
        try:
            r = mod._parse_semver(fx.get("v") or "")
            return "%d.%d.%d" % r
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
