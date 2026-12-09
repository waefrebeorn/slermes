'''twin for gateway/hosted_room_execution_policy.py:_identifier.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_room_execution_policy.py"
    PY_FN = "_identifier"
    C_FN = "hep_identifier_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.hosted_room_execution_policy")
        try:
            return mod._identifier(fx.get("value"), field=fx.get("field") or "")
        except Exception as e:
            return "exc:%s:%s" % (type(e).__name__, e)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
