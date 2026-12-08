"""twin for hermes_cli/local_runtime/supervisor.py:start."""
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
    PY_MODULE = "hermes_cli/local_runtime/supervisor.py"
    PY_FN = "start"
    C_FN = "start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._lifecycle_lock = threading.RLock()
        obj._stopping = False
        obj._stop_event = threading.Event()
        obj.proc = None
        obj._spawn = lambda: None
        obj._wait_health = lambda timeout_s: None
        obj._watch = lambda: None
        r = obj.start(timeout_s=1)
        alive = obj._watchdog.is_alive() if obj._watchdog else None
        if obj._watchdog:
            obj._watchdog.join(timeout=2)
        return "%s:%s" % (r, alive)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
