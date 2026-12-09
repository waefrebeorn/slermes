'''twin for hermes_cli/resource_limits.py:configured_nofile_soft_limit.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/resource_limits.py"
    PY_FN = "configured_nofile_soft_limit"
    C_FN = "rlim_nofile_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.resource_limits")
        r = mod.configured_nofile_soft_limit(fx.get("config"))
        return "null" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
