'''twin for hermes_cli/browser_connect.py:_detach_kwargs.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/browser_connect.py"
    PY_FN = "_detach_kwargs"
    C_FN = "bc_detach_kwargs_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.browser_connect")
        d = mod._detach_kwargs(fx.get("system") or "")
        if "start_new_session" in d:
            return "start_new_session:true"
        if "creationflags" in d:
            return "creationflags:%d" % d["creationflags"]
        return "{}"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
