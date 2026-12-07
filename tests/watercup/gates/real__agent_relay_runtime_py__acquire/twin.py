"""twin for agent/relay_runtime.py:acquire."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "acquire"
    C_FN = "acquire"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "acquire" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._owners = set()
        obj._lock = _th.Lock()
        obj._state = None
        obj._activation = None
        obj._preflight = lambda relay: fx.get("preflight_state")
        owner = object()
        r = obj.acquire(owner, types.SimpleNamespace())
        return "%s|%s" % (r, id(owner) in obj._owners)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
