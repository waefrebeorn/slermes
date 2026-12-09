'''twin for gateway/hosted_room_peer.py:_exact_fields.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_peer.py"
    PY_FN = "_exact_fields"
    C_FN = "hpeer_exact_fields_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.hosted_room_peer")
        try:
            r = mod._exact_fields(fx.get("value"), label=fx.get("label") or "", required=frozenset(fx.get("required") or []), optional=frozenset(fx.get("optional") or []))
            return _json.dumps(dict(r))
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
