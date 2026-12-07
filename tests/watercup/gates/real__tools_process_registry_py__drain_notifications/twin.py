"""twin for tools/process_registry.py:drain_notifications."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "drain_notifications"
    C_FN = "drain_notifications"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        import queue as _queue_mod
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj.completion_queue = _queue_mod.Queue()
        obj._completion_consumed = set()
        obj._poll_observed = set()
        obj._running = {}
        obj._finished = {}
        try:
            r = obj.drain_notifications(fx.get("session_key"))
            return "count:%d" % len(r) if isinstance(r, list) else str(type(r).__name__)
        except TypeError:
            r = obj.drain_notifications()
            return "count:%d" % len(r) if isinstance(r, list) else str(type(r).__name__)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
