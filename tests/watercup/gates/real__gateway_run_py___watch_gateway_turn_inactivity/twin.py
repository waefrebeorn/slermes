"""twin for gateway/run.py:_watch_gateway_turn_inactivity."""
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
    PY_MODULE = "gateway/run.py"
    PY_FN = "_watch_gateway_turn_inactivity"
    C_FN = "_watch_gateway_turn_inactivity"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _done = threading.Event()
        _done.set()
        try:
            r = self._fn(agent_holder=None, task_id=fx.get("task_id") or "t", process_baseline=0, timeout=1.0, worker_done=_done, timeout_fired=threading.Event(), cleanup_lock=threading.Lock(), poll_interval=0.01)
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
