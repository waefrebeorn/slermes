'''twin for hermes_cli/webhook.py:_subscriptions_path.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/webhook.py"
    PY_FN = "_subscriptions_path"
    C_FN = "wh_subscriptions_path_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.webhook")
        from pathlib import Path as _P
        orig = getattr(mod, "get_hermes_home", None) or getattr(_sys.modules.get("hermes_constants"), "get_hermes_home", None)
        _hc = _sys.modules.get("hermes_constants")
        if _hc is not None and hasattr(_hc, "get_hermes_home"):
            _hc.get_hermes_home = lambda: _P(fx.get("home") or "")
        try:
            return str(mod._subscriptions_path()).replace(chr(92), "/")
        finally:
            if _hc is not None and orig is not None:
                _hc.get_hermes_home = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
