'''twin for toolsets.py:validate_toolset.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "toolsets.py"
    PY_FN = "validate_toolset"
    C_FN = "ts_validate_toolset_json"

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        fx = _json.loads(inp)
        mod = _sys.modules.get("toolsets")
        import types as _types
        _orig_p = getattr(mod, "_get_plugin_toolset_names", None)
        _orig_r = getattr(mod, "_get_registry_toolset_aliases", None)
        _orig_g = getattr(mod, "get_toolset", None)
        if _orig_p is not None:
            mod._get_plugin_toolset_names = lambda: set(fx.get("plugin_names") or [])
        if _orig_r is not None:
            mod._get_registry_toolset_aliases = lambda: set(fx.get("registry_aliases") or [])
        if _orig_g is not None:
            mod.get_toolset = lambda _n: object() if fx.get("hermes_get_toolset_found") else None
        try:
            return "true" if mod.validate_toolset(fx.get("name") or "") else "false"
        finally:
            if _orig_p is not None:
                mod._get_plugin_toolset_names = _orig_p
            if _orig_r is not None:
                mod._get_registry_toolset_aliases = _orig_r
            if _orig_g is not None:
                mod.get_toolset = _orig_g

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
