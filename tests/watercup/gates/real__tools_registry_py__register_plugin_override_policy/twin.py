"""twin for tools/registry.py:register_plugin_override_policy."""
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
    PY_FN = "register_plugin_override_policy"
    C_FN = "register_plugin_override_policy"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "register_plugin_override_policy" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._plugin_override_policy = {}
        obj._plugin_module_scopes = {}
        obj.register_plugin_override_policy(fx.get("module_namespace") or "hermes_plugins.foo", True)
        return "recorded" if obj._plugin_override_policy else "empty"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
