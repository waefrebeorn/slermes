'''twin for hermes_cli/model_normalize.py:_normalize_provider_alias.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/model_normalize.py"
    PY_FN = "_normalize_provider_alias"
    C_FN = "mn33_normalize_provider_alias_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.models as _models
        mod = _sys.modules.get("hermes_cli.model_normalize")
        _orig = getattr(_models, "normalize_provider", None)
        if _orig is not None:
            _models.normalize_provider = lambda n: (fx.get("alias_map") or {}).get(n, n)
        try:
            return mod._normalize_provider_alias(fx.get("provider_name") or "")
        finally:
            if _orig is not None:
                _models.normalize_provider = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
