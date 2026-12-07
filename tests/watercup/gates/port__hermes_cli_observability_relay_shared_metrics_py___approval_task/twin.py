"""twin for hermes_cli/observability/relay_shared_metrics.py:_approval_task."""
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
    PY_FN = "_approval_task"
    C_FN = "_approval_task"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_approval_task" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        rt = getattr(self._mod, "relay_runtime", None)
        saved_active = getattr(rt, "active_turn", None) if rt is not None else None
        obj = object.__new__(owner_cls)
        obj._task_pair = lambda event: ("sess", "task")
        try:
            if rt is not None and saved_active is not None:
                rt.active_turn = lambda: None
            r = obj._approval_task({})
            return "%s|%s" % (r[0], r[1])
        finally:
            if rt is not None and saved_active is not None:
                rt.active_turn = saved_active

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
