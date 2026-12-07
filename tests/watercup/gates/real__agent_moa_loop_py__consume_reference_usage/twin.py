"""twin for agent/moa_loop.py:consume_reference_usage."""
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
    PY_MODULE = "agent/moa_loop.py"
    PY_FN = "consume_reference_usage"
    C_FN = "consume_reference_usage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "consume_reference_usage" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._accounting_lock = threading.RLock()
        obj._pending_reference_usage = None
        obj._pending_reference_cost = None
        r = obj.consume_reference_usage()
        return "%s|%s" % (type(r[0]).__name__, r[1]) if isinstance(r, tuple) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
