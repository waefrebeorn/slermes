'''twin for toolsets.py:validate_toolset.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/toolsets.py'
    PY_FN = 'validate_toolset'
    C_FN = 'ts48_validate_toolset_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        _S = "probe_ts"
        mod.TOOLSETS = {_S} if fx.get("in_toolsets") else set()
        _o1 = getattr(mod, "RETIRED_CORE_BUNDLES", None)
        if _o1 is not None:
            mod.RETIRED_CORE_BUNDLES = {_S} if fx.get("in_retired") else set()
        _g = mod.validate_toolset.__globals__
        _op = _g.get("_get_plugin_toolset_names")
        _oa = _g.get("_get_registry_toolset_aliases")
        _og = _g.get("get_toolset")
        if _op is not None:
            _g["_get_plugin_toolset_names"] = lambda: {_S} if fx.get("in_plugin") else set()
        if _oa is not None:
            _g["_get_registry_toolset_aliases"] = lambda: {_S} if fx.get("in_aliases") else set()
        if _og is not None:
            _g["get_toolset"] = lambda n: object() if fx.get("hermes_found") else None
        try:
            r = mod.validate_toolset(fx.get("name") or "")
        finally:
            if _op is not None:
                _g["_get_plugin_toolset_names"] = _op
            if _oa is not None:
                _g["_get_registry_toolset_aliases"] = _oa
            if _og is not None:
                _g["get_toolset"] = _og
        return "true" if r else "false"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
