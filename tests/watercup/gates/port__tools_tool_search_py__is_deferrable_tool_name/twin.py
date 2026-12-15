"""twin for tools/deferral.py::is_deferrable_tool_name (was: tools/tool_search.py, module moved).

The old twin looked up sys.modules['tools.tool_search'] -- a module that no longer exists and was never
imported -- so every case raised AttributeError on NoneType and every cup was the same constant. It now
imports tools.deferral and patches the four module-level seams the function reads, restoring them after.
"""
import importlib
import json as _json

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "tools/deferral.py"
    PY_FN = "is_deferrable_tool_name"
    C_FN = "ts45_is_deferrable_tool_name_json"

    def call(self, inp, inputs, idx=0):
        fx = _json.loads(inp)
        mod = importlib.import_module("tools.deferral")
        name = fx.get("name") or ""
        saved = (mod.BRIDGE_TOOL_NAMES, mod._core_tool_names, mod._registry_toolset, mod._DIRECT_SURFACE_TOOLSETS)
        try:
            mod.BRIDGE_TOOL_NAMES = {name} if fx.get("in_bridge") else set()
            mod._core_tool_names = lambda: {name} if fx.get("in_core") else set()
            mod._registry_toolset = lambda n: fx.get("toolset")
            mod._DIRECT_SURFACE_TOOLSETS = set(fx.get("direct_surface") or [])
            dt = frozenset(fx.get("defer_set")) if fx.get("defer_set") is not None else None
            r = mod.is_deferrable_tool_name(name, dt)
        finally:
            (mod.BRIDGE_TOOL_NAMES, mod._core_tool_names, mod._registry_toolset, mod._DIRECT_SURFACE_TOOLSETS) = saved
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
