'''twin for hermes_cli/session_filters.py:parse_duration_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_filters.py"
    PY_FN = "parse_duration_seconds"
    C_FN = "sf_parse_duration_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.session_filters")
        r = mod.parse_duration_seconds(fx.get("value") or "")
        return "null" if r is None else repr(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
