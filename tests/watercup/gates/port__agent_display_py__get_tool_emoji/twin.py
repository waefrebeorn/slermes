'''twin for agent/display.py:get_tool_emoji.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/display.py"
    PY_FN = "get_tool_emoji"
    C_FN = "disp_tool_emoji_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.display")
        import types as _types
        _skin = None
        if fx.get("skin_emojis") is not None:
            _skin = _types.SimpleNamespace(tool_emojis=fx.get("skin_emojis"))
        orig = getattr(mod, "_get_skin", None)
        if orig is not None:
            mod._get_skin = lambda: _skin
        try:
            import tools.registry as _reg
            _orig_e = getattr(_reg.registry, "get_emoji", None)
            if _orig_e is not None:
                _reg.registry.get_emoji = lambda _n, default="": (fx.get("registry_emoji") or "")
            try:
                return mod.get_tool_emoji(fx.get("tool_name") or "", fx.get("default") or "")
            finally:
                if _orig_e is not None:
                    _reg.registry.get_emoji = _orig_e
        finally:
            if orig is not None:
                mod._get_skin = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
