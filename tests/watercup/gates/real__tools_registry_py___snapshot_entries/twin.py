"""twin for tools/registry.py:_snapshot_entries."""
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
    PY_FN = "_snapshot_entries"
    C_FN = "_snapshot_entries"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_snapshot_entries" in vars(_v):
                owner_cls = _v
                break
        mod = self._mod
        saved_home = getattr(mod, "hermes_home_key", None)
        saved_slot = getattr(mod, "_session_slot_key", None)
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.Lock()
        obj._tools = {"a": 1, "b": 2}
        obj._scoped_tools = {}
        try:
            if saved_home is not None:
                mod.hermes_home_key = lambda scope=None: "home"
            if saved_slot is not None:
                mod._session_slot_key = lambda: "slot"
            r = obj._snapshot_entries()
            return "count:%d" % len(r)
        finally:
            if saved_home is not None:
                mod.hermes_home_key = saved_home
            if saved_slot is not None:
                mod._session_slot_key = saved_slot

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
