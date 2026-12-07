"""twin for hermes_cli/observability/relay_shared_metrics.py:deactivate."""
import contextvars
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
    PY_MODULE = "hermes_cli/observability/relay_shared_metrics.py"
    PY_FN = "deactivate"
    C_FN = "deactivate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "deactivate" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._sessions_lock = threading.RLock()
        obj._sessions = {}
        obj._task_sessions_lock = threading.RLock()
        obj._task_sessions = {}
        obj._turn_sessions = {}
        obj._abort_session = lambda session, event: True
        obj._lineage_lock = threading.RLock()
        obj._lineages = {}
        obj._lineage_of = {}
        obj._send_lock = threading.RLock()
        obj._send_thread = None
        obj._active = True
        obj._registered = False
        obj.subscriber = types.SimpleNamespace(deactivate=lambda: None)
        r = obj.deactivate()
        return "inactive" if obj._active is False else "active"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
