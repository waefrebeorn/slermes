"""twin for tools/registry.py:plugin_scope_for_callable."""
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
    PY_FN = "plugin_scope_for_callable"
    C_FN = "plugin_scope_for_callable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "plugin_scope_for_callable" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._plugin_module_scopes = {"hermes_plugins.foo": {"scope1"}}
        obj.current_scope_key = lambda: None
        def _plain():
            pass
        r = obj.plugin_scope_for_callable(_plain)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
