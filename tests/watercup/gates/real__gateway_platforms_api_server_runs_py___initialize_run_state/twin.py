"""twin for gateway/platforms/api_server_runs.py:_initialize_run_state."""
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
    PY_FN = "_initialize_run_state"
    C_FN = "_initialize_run_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace()
        fake_store = types.SimpleNamespace(durable=True)
        self._fn(obj, store_factory=lambda: fake_store)
        return "%s:%s:%d" % (obj._run_idempotency_store is fake_store, obj._run_owner_pid == os.getpid(), len(obj._run_statuses))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
