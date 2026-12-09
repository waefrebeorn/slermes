'''twin for hermes_cli/context_switch_guard.py:_threshold_tokens.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/context_switch_guard.py"
    PY_FN = "_threshold_tokens"
    C_FN = "csg25_threshold_tokens_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        mod = _sys.modules.get("hermes_cli.context_switch_guard")
        _c = _types.SimpleNamespace()
        if fx.get("preview") is not None:
            _pv = fx.get("preview")
            _c.preview_threshold_tokens = lambda model, ctx, prov="": _pv
        _c.threshold_percent = fx.get("threshold_percent")
        return str(mod._threshold_tokens(_c, fx.get("model") or "", fx.get("context_length") or 0, fx.get("provider") or ""))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
