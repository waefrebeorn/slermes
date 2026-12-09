'''twin for hermes_cli/dashboard_procs.py:_normalize_dashboard_cmdline.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/dashboard_procs.py"
    PY_FN = "_normalize_dashboard_cmdline"
    C_FN = "dp26_normalize_cmdline_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.dashboard_procs")
        return ",".join(mod._normalize_dashboard_cmdline(fx.get("argv") or []))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
