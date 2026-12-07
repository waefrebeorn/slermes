"""twin for hermes_cli/observability/relay_shared_metrics.py:_finish_tool_call."""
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
    PY_FN = "_finish_tool_call"
    C_FN = "_finish_tool_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("_Runtime")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_finish_tool_call" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        calls = []
        obj = object.__new__(owner_cls)
        obj._guarded = lambda msg, cb, *a, **kw: calls.append(1)
        obj._event_metadata = lambda: {}
        obj.relay = types.SimpleNamespace(tools=types.SimpleNamespace(call_end=lambda *a, **kw: None), ToolExecutionResult=lambda fields: fields)
        task = types.SimpleNamespace(task_id="t1")
        tool_call = types.SimpleNamespace(category="c", tool_name="n", approval_outcome=None, started_ns=0, handle="h")
        r = obj._finish_tool_call(task, tool_call, {})
        return "guarded:%d" % len(calls)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
