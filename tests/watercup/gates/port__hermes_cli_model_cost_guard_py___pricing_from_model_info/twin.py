'''twin for hermes_cli/model_cost_guard.py:_pricing_from_model_info.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_cost_guard.py"
    PY_FN = "_pricing_from_model_info"
    C_FN = "mcg33_pricing_from_model_info_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        from decimal import Decimal as _Dec
        mod = _sys.modules.get("hermes_cli.model_cost_guard")
        _orig = getattr(mod, "_to_decimal", None)
        if _orig is not None:
            mod._to_decimal = lambda x: _Dec(str(x)) if x is not None else None
        try:
            if not fx.get("has_info"):
                _info = None
            else:
                _info = _types.SimpleNamespace(cost_input=fx.get("cost_input"), cost_output=fx.get("cost_output"))
                _info.has_cost_data = lambda: bool(fx.get("has_cost"))
            _i, _o, _s = mod._pricing_from_model_info(_info)
            return "%s|%s|%s" % (_i, _o, _s)
        finally:
            if _orig is not None:
                mod._to_decimal = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
