'''twin for hermes_cli/auth.py:get_auth_provider_display_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "get_auth_provider_display_name"
    C_FN = "au_display_name_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import time as _time
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.auth")
        _orig = mod.PROVIDER_REGISTRY
        import types as _types2
        _reg = {}
        for _k, _v in (fx.get("registry") or {}).items():
            _reg[_k] = _types2.SimpleNamespace(name=_v)
        mod.PROVIDER_REGISTRY = _reg
        try:
            return mod.get_auth_provider_display_name(fx.get("provider_id") or "")
        finally:
            mod.PROVIDER_REGISTRY = _orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
