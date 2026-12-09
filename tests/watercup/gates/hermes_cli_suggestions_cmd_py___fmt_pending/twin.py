'''twin for hermes_cli/suggestions_cmd.py:_fmt_pending.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/suggestions_cmd.py"
    PY_FN = "_fmt_pending"
    C_FN = "sgc_fmt_pending_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.suggestions_cmd")
        return mod._fmt_pending(fx.get("pending") or [])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
