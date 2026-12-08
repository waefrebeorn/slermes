"""twin for gateway/platforms/api_server_runs.py:_sweep_orphaned_runs_once."""
import asyncio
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
    PY_FN = "_sweep_orphaned_runs_once"
    C_FN = "_sweep_orphaned_runs_once"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_run_streams_created={}, _run_streams={}, _active_run_tasks={}, _run_approval_sessions={}, _run_statuses={}, _RUN_STREAM_TTL=3600.0, _RUN_STATUS_TTL=3600.0, _run_idempotency_ids=set())
        return str(self._fn(obj, now=1000.0))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
