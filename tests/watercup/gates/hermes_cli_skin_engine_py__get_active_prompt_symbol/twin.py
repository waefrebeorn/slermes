'''twin for hermes_cli/skin_engine.py:get_active_prompt_symbol.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/skin_engine.py"
    PY_FN = "get_active_prompt_symbol"
    C_FN = "se_get_prompt_symbol_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.skin_engine")
        import types as _types
        _br = fx.get("branding") or {}
        class _FakeSkin:
            def get_branding(self, key, fallback):
                if fx.get("raises"):
                    raise RuntimeError("no skin")
                return _br.get(key, fallback)
        orig = getattr(mod, "get_active_skin", None)
        if orig is not None:
            mod.get_active_skin = lambda: _FakeSkin()
        try:
            return mod.get_active_prompt_symbol(fx.get('fallback')) if 'fallback' in fx else mod.get_active_prompt_symbol()
        finally:
            if orig is not None:
                mod.get_active_skin = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
