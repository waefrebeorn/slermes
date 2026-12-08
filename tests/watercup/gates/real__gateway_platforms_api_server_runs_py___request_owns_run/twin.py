"""twin for gateway/platforms/api_server_runs.py:_request_owns_run."""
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
    PY_FN = "_request_owns_run"
    C_FN = "_request_owns_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_run_idempotency_scope=lambda req: "scope1", _run_owners={"r1": "scope1"})
        return str(self._fn(obj, types.SimpleNamespace(), "r1"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
