'''twin for hermes_cli/loops.py:response_signals_complete.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "response_signals_complete"
    C_FN = "lp_response_signals_complete_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.loops")
        return "true" if mod.response_signals_complete(fx.get("response") or "") else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
