"""twin for agent/lsp/manager.py:run."""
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
    PY_FN = "run"
    C_FN = "run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_BackgroundLoop")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._loop = None
        obj._thread = None
        obj._ready = threading.Event()
        try:
            r = obj.run(asyncio.sleep(0))
            return str(r)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
