'''twin for hermes_cli/models.py:parse_model_input.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/models.py"
    PY_FN = "parse_model_input"
    C_FN = "ms33_parse_model_input_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.models")
        _orig_k = getattr(mod, "_KNOWN_PROVIDER_NAMES", None)
        _orig_np = getattr(mod, "normalize_provider", None)
        if _orig_k is not None:
            mod._KNOWN_PROVIDER_NAMES = set(fx.get("known") or [])
        if _orig_np is not None:
            mod.normalize_provider = lambda n: (fx.get("normalize_map") or {}).get(n, n)
        try:
            _p, _m = mod.parse_model_input(fx.get("raw") or "", fx.get("current_provider") or "", custom_ids=set(fx.get("custom_ids") or []))
            return "%s|%s" % (_p, _m)
        finally:
            if _orig_k is not None:
                mod._KNOWN_PROVIDER_NAMES = _orig_k
            if _orig_np is not None:
                mod.normalize_provider = _orig_np

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
