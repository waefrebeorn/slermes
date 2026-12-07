"""twin for agent/relay_runtime.py:_finish_shutdown."""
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
    PY_FN = "_finish_shutdown"
    C_FN = "_finish_shutdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_finish_shutdown" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._sessions = {}
        obj._sessions_lock = _th.Lock()
        obj._plugin_configuration_registered = False
        obj._shutdown_started = True
        obj._shutdown_complete = _th.Event()
        obj._close_session = lambda event: None
        r = obj._finish_shutdown()
        return "done:%s" % getattr(obj, "_shutdown_started", None)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
