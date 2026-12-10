'''twin for hermes_cli/model_cost_guard.py:_can_trust_model_info_pricing.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_cost_guard.py"
    PY_FN = "_can_trust_model_info_pricing"
    C_FN = "mcg33_can_trust_pricing_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.model_cost_guard")
        _orig = getattr(mod, "models_dev_id_for", None)
        if _orig is not None:
            mod.models_dev_id_for = lambda n: (fx.get("id_map") or {}).get(n)
        try:
            _info = _types.SimpleNamespace(provider_id=fx.get("actual")) if fx.get("has_info") else None
            return "true" if mod._can_trust_model_info_pricing(fx.get("provider"), _info) else "false"
        finally:
            if _orig is not None:
                mod.models_dev_id_for = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
