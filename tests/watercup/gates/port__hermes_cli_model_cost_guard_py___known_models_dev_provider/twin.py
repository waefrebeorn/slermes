'''twin for hermes_cli/model_cost_guard.py:_known_models_dev_provider.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_cost_guard.py"
    PY_FN = "_known_models_dev_provider"
    C_FN = "mcg33_known_provider_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.model_cost_guard")
        _orig = getattr(mod, "models_dev_id_for", None)
        if _orig is not None:
            mod.models_dev_id_for = lambda n: (fx.get("id_map") or {}).get(n)
        try:
            r = mod._known_models_dev_provider(fx.get("provider"))
            return "null" if r is None else r
        finally:
            if _orig is not None:
                mod.models_dev_id_for = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
