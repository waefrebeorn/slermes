'''twin for agent/display.py:get_skin_tool_prefix.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "agent/display.py"
    PY_FN = "get_skin_tool_prefix"
    C_FN = "disp_skin_tool_prefix_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("agent.display")
        import types as _types
        _skin = _types.SimpleNamespace(tool_prefix=fx.get("tool_prefix")) if fx.get("has_skin") else None
        orig = getattr(mod, "_get_skin", None)
        if orig is not None:
            mod._get_skin = lambda: _skin
        try:
            return mod.get_skin_tool_prefix()
        finally:
            if orig is not None:
                mod._get_skin = orig

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
