"""twin for tools/registry.py:_plugin_owner_of."""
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
    PY_FN = "_plugin_owner_of"
    C_FN = "_plugin_owner_of"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_plugin_owner_of" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.Lock()
        obj._plugin_module_scopes = {}
        def _plain():
            pass
        r = obj._plugin_owner_of(_plain)
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
