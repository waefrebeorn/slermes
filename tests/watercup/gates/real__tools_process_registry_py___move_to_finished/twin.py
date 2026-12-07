"""twin for tools/process_registry.py:_move_to_finished."""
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
    PY_FN = "_move_to_finished"
    C_FN = "_move_to_finished"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        session = types.SimpleNamespace(id="s1")
        obj._running = {"s1": session}
        obj._finished = {}
        obj._completion_consumed = set()
        obj._poll_observed = set()
        try:
            r = obj._move_to_finished(session)
            return "%s|%s" % (r, "s1" in obj._finished)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
