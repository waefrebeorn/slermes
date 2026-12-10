'''twin for tools/registry.py:_plugin_owner_of.'''
from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = 'tools/registry.py'
    PY_FN = '_plugin_owner_of'
    C_FN = 'rg48_plugin_owner_of_json'

    def call(self, inp, inputs, idx=0):
        import json as _json
        import sys as _sys
        import os as _os
        fx = _json.loads(inp)
        mod = self._mod
        obj = object.__new__(mod.ToolRegistry)
        obj._callable_module = lambda h: fx.get("module")
        obj._plugin_namespace_of_module = lambda m: fx.get("namespace")
        r = obj._plugin_owner_of(lambda: None)
        return r if r is not None else "null"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
