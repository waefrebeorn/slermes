'''twin for gateway/platforms/base.py:BasePlatformAdapter._get_ephemeral_system_ttl_default.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "BasePlatformAdapter._get_ephemeral_system_ttl_default"
    C_FN = "bp_ttl_default_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("gateway.platforms.base")
        import types as _types
        _inst = _types.SimpleNamespace()
        orig = getattr(mod, "_config_section", None)
        def _fake(_name):
            if fx.get("config_missing"):
                # _or_default catches (TypeError, ValueError) only -- an unreadable config surfaces as
                # one of those (numeric/env coercion), so that is the faithful failure here
                raise ValueError("no config")
            return fx.get("display") or {}
        if orig is not None:
            mod._config_section = _fake
        try:
            return str(mod.BasePlatformAdapter._get_ephemeral_system_ttl_default(_inst))
        finally:
            if orig is not None:
                mod._config_section = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
