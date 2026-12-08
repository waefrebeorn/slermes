"""twin for gateway/platforms/api_server_runs.py:_idempotency_capabilities."""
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
    PY_FN = "_idempotency_capabilities"
    C_FN = "_idempotency_capabilities"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace()
        obj._run_idempotency_store = types.SimpleNamespace(durable=True)
        r = self._fn(obj, store_type=types.SimpleNamespace(RETENTION_SECONDS=3600))
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
