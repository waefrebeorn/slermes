"""twin for tools/registry.py:_plugin_override_allowed."""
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
    PY_FN = "_plugin_override_allowed"
    C_FN = "_plugin_override_allowed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_plugin_override_allowed" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        pol = types.SimpleNamespace(allowed=True)
        obj._plugin_override_policy = {("scope1", "hermes_plugins.foo"): pol}
        r = obj._plugin_override_allowed(fx.get("scope") or "scope1", fx.get("module_namespace") or "hermes_plugins.foo")
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
