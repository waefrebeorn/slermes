'''twin for hermes_cli/oneshot.py:_normalize_toolsets.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/oneshot.py"
    PY_FN = "_normalize_toolsets"
    C_FN = "os_normalize_toolsets_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.oneshot")
        r = mod._normalize_toolsets(fx.get("toolsets"))
        return "null" if r is None else ",".join(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
