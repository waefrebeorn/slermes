'''twin for hermes_cli/status.py:redact_key.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/status.py"
    PY_FN = "redact_key"
    C_FN = "cfg37_redact_key_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        import types as _types
        import agent.redact as _redact
        import hermes_cli.config as _cfg
        _o1 = getattr(_redact, "mask_secret", None)
        _o2 = getattr(_cfg, "color", None)
        _o3 = getattr(_cfg, "Colors", None)
        if _o1 is not None:
            _redact.mask_secret = lambda key, empty = "": fx.get("masked") if key else empty
        if _o2 is not None:
            _cfg.color = lambda text, *a, **k: text
        if _o3 is not None:
            _cfg.Colors = _types.SimpleNamespace(DIM="")
        try:
            return _cfg.redact_key(fx.get("key") or "")
        finally:
            if _o1 is not None: _redact.mask_secret = _o1
            if _o2 is not None: _cfg.color = _o2
            if _o3 is not None: _cfg.Colors = _o3

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
