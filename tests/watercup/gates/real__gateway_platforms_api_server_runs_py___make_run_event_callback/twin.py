"""twin for gateway/platforms/api_server_runs.py:_make_run_event_callback."""
import asyncio
import importlib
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
    PY_MODULE = "gateway/platforms/api_server_runs.py"
    PY_FN = "_make_run_event_callback"
    C_FN = "_make_run_event_callback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        pushed = []
        class _Q:
            def put_nowait(self, ev):
                pushed.append(ev)
        class _Loop:
            def call_soon_threadsafe(self, fn, *a):
                fn(*a)
        obj = types.SimpleNamespace(_run_statuses={"r1": {"status": "running"}}, _run_streams={"r1": _Q()})
        states = []
        obj._set_run_status = lambda rid, st, **kw: states.append((rid, st, kw.get("last_event")))
        api = types.SimpleNamespace(redact_sensitive_text=lambda text, force=False: text)
        cb = self._fn(obj, "r1", _Loop(), _api_server=api)
        cb("tool.started", "read_file", "prev", {}, tool_call_id="c1")
        return "%d:%s:%s" % (len(pushed), pushed[0].get("tool_call_id") if pushed else "", states[0][2] if states else "")


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
