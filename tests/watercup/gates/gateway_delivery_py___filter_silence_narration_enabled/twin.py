"""twin for gateway/delivery.py:_filter_silence_narration_enabled."""
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/delivery.py"
    PY_FN = "_filter_silence_narration_enabled"
    C_FN = "filter_silence_narration_enabled"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import types as _t
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.delivery")
        cls = None
        for name in dir(mod):
            o = getattr(mod, name)
            if isinstance(o, type) and hasattr(o, "_filter_silence_narration_enabled"):
                cls = o
                break
        obj = cls.__new__(cls)
        if fx.get("config_missing_attr"):
            obj.config = _t.SimpleNamespace()
        else:
            obj.config = _t.SimpleNamespace(filter_silence_narration=fx.get("filter"))
        return "true" if obj._filter_silence_narration_enabled() else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
