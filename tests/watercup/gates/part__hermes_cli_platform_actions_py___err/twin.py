'''twin for hermes_cli/platform_actions.py:_err.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/platform_actions.py"
    PY_FN = "_err"
    C_FN = "pa_err_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.platform_actions")
        return _json.dumps(mod._err(fx.get("code") or "", fx.get("detail") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
