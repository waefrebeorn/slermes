'''twin for tools/tool_search.py:is_deferrable_tool_name.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/tool_search.py'
    PY_FN = 'is_deferrable_tool_name'
    C_FN = 'ts45_is_deferrable_tool_name_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = _sys.modules.get('tools.tool_search')
        mod.BRIDGE_TOOL_NAMES = {fx.get("name")} if fx.get("in_bridge") else set()
        mod._core_tool_names = lambda: {fx.get("name")} if fx.get("in_core") else set()
        mod._registry_toolset = lambda n: fx.get("toolset")
        mod._DIRECT_SURFACE_TOOLSETS = set(fx.get("direct_surface") or [])
        _dt = frozenset(fx.get("defer_set")) if fx.get("defer_set") is not None else None
        r = mod.is_deferrable_tool_name(fx.get("name") or "", _dt)
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
