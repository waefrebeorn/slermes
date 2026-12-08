"""twin for gateway/platforms/api_server_runs.py:_close_run_state."""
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
    PY_FN = "_close_run_state"
    C_FN = "_close_run_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        closed = []
        obj = types.SimpleNamespace(_run_idempotency_store=types.SimpleNamespace(close=lambda: closed.append(1)), name="api")
        self._fn(obj)
        return str(closed)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
