'''twin for hermes_constants.py:resolve_reasoning_config.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_constants.py"
    PY_FN = "resolve_reasoning_config"
    C_FN = "hc_resolve_reasoning_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_constants")
        r = mod.resolve_reasoning_config(fx.get("cfg"), fx.get("model") or "")
        if r is None:
            return "null"
        return "%d|%s" % (1 if r.get("enabled") else 0, r.get("effort", ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
