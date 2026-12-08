"""twin for gateway/platforms/api_server_runs.py:_durable_run_status."""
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
    PY_FN = "_durable_run_status"
    C_FN = "_durable_run_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        auth = importlib.import_module("gateway.platforms.api_server_authority_runs")
        auth.run_projection = lambda self_, rid: None
        obj = types.SimpleNamespace(_run_statuses={"r1": {"status": "running", "model": "m"}}, _run_idempotency_ids=set(), _run_owners={}, _run_idempotency_store=types.SimpleNamespace(extend_retention=lambda *a: None, status_for_run=lambda *a, **k: None))
        obj._run_idempotency_scope = lambda req: "scope1"
        self._mod._room_retention_until = lambda req: 0.0
        r = self._fn(obj, types.SimpleNamespace(), "r1")
        return str(r.get("status") if isinstance(r, dict) else r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
