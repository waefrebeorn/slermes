"""twin for gateway/platforms/api_server_runs.py:_run_idempotency_scope."""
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
    PY_FN = "_run_idempotency_scope"
    C_FN = "_run_idempotency_scope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_room_grant_token=lambda req: None, _expected_api_key=lambda: "key1")
        api = types.SimpleNamespace(_api_request_profile=types.SimpleNamespace(get=lambda: "default"))
        return str(self._fn(obj, types.SimpleNamespace(), _api_server=api))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
