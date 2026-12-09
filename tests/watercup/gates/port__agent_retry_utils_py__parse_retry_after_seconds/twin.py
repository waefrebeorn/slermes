'''twin for agent/retry_utils.py:parse_retry_after_seconds.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/retry_utils.py"
    PY_FN = "parse_retry_after_seconds"
    C_FN = "ru_parse_retry_after_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.retry_utils")
        if fx.get("headers") is not None:
            r = mod.parse_retry_after_seconds(fx.get("headers") or {})
        else:
            r = mod.parse_retry_after_seconds(fx.get("value"))
        return "null" if r is None else repr(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
