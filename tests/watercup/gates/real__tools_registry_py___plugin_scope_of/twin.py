"""twin for tools/registry.py:_plugin_scope_of."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_plugin_scope_of"
    C_FN = "_plugin_scope_of"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_plugin_scope_of" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.Lock()
        obj._plugin_module_scopes = {"hermes_plugins.foo": {"scope1"}}
        obj.current_scope_key = lambda: None
        r = obj._plugin_scope_of(fx.get("module_namespace") or "hermes_plugins.foo")
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
