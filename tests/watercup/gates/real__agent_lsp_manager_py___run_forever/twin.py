"""twin for agent/lsp/manager.py:_run_forever."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/manager.py"
    PY_FN = "_run_forever"
    C_FN = "_run_forever"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_BackgroundLoop")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._loop = None
        obj._thread = None
        obj._ready = threading.Event()
        t = threading.Thread(target=obj._run_forever)
        t.start()
        ready = obj._ready.wait(timeout=2.0)
        ok = bool(ready and obj._loop is not None)
        if obj._loop is not None:
            obj._loop.call_soon_threadsafe(obj._loop.stop)
        t.join(timeout=2.0)
        return str(ok)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
