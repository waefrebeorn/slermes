'''twin for hermes_cli/models.py:_model_dedup_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "_model_dedup_key"
    C_FN = "ms33_model_dedup_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import hermes_cli.model_search as _ms
        mod = _sys.modules.get("hermes_cli.models")
        _orig = getattr(_ms, "model_alias_canonical", None)
        if _orig is not None:
            _ms.model_alias_canonical = lambda k: (fx.get("alias_map") or {}).get(k, k)
        try:
            return mod._model_dedup_key(fx.get("model_id") or "")
        finally:
            if _orig is not None:
                _ms.model_alias_canonical = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
