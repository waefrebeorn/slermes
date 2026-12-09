'''twin for hermes_cli/banner.py:_skin_color (skin patched).'''
from watercup_twin_runtime import TwinBase


class _FakeSkin:
    def __init__(self, colors, raises):
        self._colors = colors or {}
        self._raises = raises

    def get_color(self, key, fallback=""):
        if self._raises:
            raise RuntimeError("skin boom")
        return self._colors.get(key, fallback)


class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/banner.py"
    PY_FN = "_skin_color"
    C_FN = "bn_skin_color_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("hermes_cli.banner")
        orig = getattr(mod, "_active_skin", None)
        fake = _FakeSkin(fx.get("colors"), bool(fx.get("raises")))
        if orig is not None:
            mod._active_skin = lambda: fake
        try:
            return mod._skin_color(fx.get("key") or "", fx.get("fallback") or "")
        finally:
            if orig is not None:
                mod._active_skin = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
