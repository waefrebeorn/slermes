"""twin for gateway/platforms/api_server_runs.py:_set_run_status."""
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
    PY_FN = "_set_run_status"
    C_FN = "_set_run_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_run_statuses={}, _run_shutdown_requested_at=None, _run_idempotency_ids=set(), _run_idempotency_store=types.SimpleNamespace(update_status=lambda *a: None))
        r = self._fn(obj, fx.get("run_id") or "r1", fx.get("status") or "running")
        return "%s:%s:%s" % (r.get("object"), r.get("run_id"), r.get("status"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
