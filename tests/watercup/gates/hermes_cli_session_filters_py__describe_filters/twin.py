'''twin for hermes_cli/session_filters.py:describe_filters.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/session_filters.py"
    PY_FN = "describe_filters"
    C_FN = "sf_describe_filters_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.session_filters")
        return mod.describe_filters(fx.get("filters") or {})

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
