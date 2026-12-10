'''twin for hermes_cli/model_cost_guard.py:_format_money.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_cost_guard.py"
    PY_FN = "_format_money"
    C_FN = "mcg33_format_money_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        from decimal import Decimal as _Dec
        mod = _sys.modules.get("hermes_cli.model_cost_guard")
        _v = fx.get("value")
        return mod._format_money(_Dec(_v) if _v is not None else None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
