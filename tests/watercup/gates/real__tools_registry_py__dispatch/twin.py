"""twin for tools/registry.py:dispatch."""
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
    PY_FN = "dispatch"
    C_FN = "dispatch"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "dispatch" in vars(_v):
                owner_cls = _v
                break
        obj = object.__new__(owner_cls)
        import threading as _th
        obj._lock = _th.RLock()
        def _h(args=None, **kw):
            return "handler-out"
        e = types.SimpleNamespace(name="a", toolset="ts", handler=_h, check_fn=None, requires_env=None, schema={"name": "a"}, is_async=False, max_result_size_chars=None)
        obj._tools = {"a": e}
        obj._scoped_tools = {}
        obj._generation = 0
        saved_home = getattr(self._mod, "hermes_home_key", None)
        saved_slot = getattr(self._mod, "_session_slot_key", None)
        try:
            if saved_home is not None:
                self._mod.hermes_home_key = lambda scope=None: "home"
            if saved_slot is not None:
                self._mod._session_slot_key = lambda: "slot"
            r = obj.dispatch(fx.get("name") or "a", {})
            return str(r)
        finally:
            if saved_home is not None:
                self._mod.hermes_home_key = saved_home
            if saved_slot is not None:
                self._mod._session_slot_key = saved_slot


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
