"""twin for hermes_cli/observability/relay_shared_metrics.py:_open_tool_call."""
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
    PY_FN = "_open_tool_call"
    C_FN = "_open_tool_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_open_tool_call" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._run_in_task = lambda task, cb, *a, **kw: "handle"
        obj._event_metadata = lambda: {}
        obj.relay = types.SimpleNamespace(tools=types.SimpleNamespace(call=lambda *a, **kw: None))
        task = types.SimpleNamespace(task_id="t1", handle="th")
        r = obj._open_tool_call(task, {})
        return "handle" if getattr(r, "handle", None) == "handle" else "other:%s" % type(r).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
