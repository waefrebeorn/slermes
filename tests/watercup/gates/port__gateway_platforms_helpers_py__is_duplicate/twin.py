'''twin for gateway/platforms/helpers.py:MessageDeduplicator.is_duplicate.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/helpers.py"
    PY_FN = "MessageDeduplicator.is_duplicate"
    C_FN = "gph_is_duplicate_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.helpers")
        import time as _time
        _inst = mod.MessageDeduplicator.__new__(mod.MessageDeduplicator)
        _inst._seen = dict(fx.get("seen") or {})
        _inst._ttl = fx.get("ttl") if fx.get("ttl") is not None else 300
        _inst._max_size = fx.get("max_size") or 2000
        _orig_t = _time.time
        _time.time = lambda: (fx.get("now") or 1000.0)
        try:
            return "true" if _inst.is_duplicate(fx.get("msg_id") or "") else "false"
        finally:
            _time.time = _orig_t

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
