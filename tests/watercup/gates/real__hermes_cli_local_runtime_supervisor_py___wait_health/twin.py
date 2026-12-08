"""twin for hermes_cli/local_runtime/supervisor.py:_wait_health."""
import contextlib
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
    PY_FN = "_wait_health"
    C_FN = "_wait_health"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LlamaServerSupervisor")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.port = 9
        obj.api_key = "k"
        obj._stop_event = threading.Event()
        obj._stop_event.set()
        obj.proc = None
        obj.log_path = Path("x.log")
        try:
            r = obj._wait_health(1)
            return str(r)
        except BaseException as exc:
            return "exc:%s:%s" % (type(exc).__name__, str(exc)[:40])


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
