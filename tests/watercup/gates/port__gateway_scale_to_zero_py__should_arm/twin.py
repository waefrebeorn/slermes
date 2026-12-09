'''twin for gateway/scale_to_zero.py:should_arm.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/scale_to_zero.py"
    PY_FN = "should_arm"
    C_FN = "stz_should_arm_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.scale_to_zero")
        return "true" if mod.should_arm(enabled=bool(fx.get("enabled")), relay_only_or_absent=bool(fx.get("relay_only_or_absent")), wake_url=fx.get("wake_url")) else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
