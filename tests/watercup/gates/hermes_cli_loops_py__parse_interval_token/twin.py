'''twin for hermes_cli/loops.py:parse_interval_token.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "parse_interval_token"
    C_FN = "lp_parse_interval_token_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.loops")
        r = mod.parse_interval_token(fx.get("token") or "")
        return "-1" if r is None else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
