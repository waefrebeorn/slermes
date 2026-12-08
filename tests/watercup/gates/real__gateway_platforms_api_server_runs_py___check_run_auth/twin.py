"""twin for gateway/platforms/api_server_runs.py:_check_run_auth."""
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
    PY_FN = "_check_run_auth"
    C_FN = "_check_run_auth"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_room_grant_token=lambda req: None, _check_auth=lambda req: "auth-result")
        api = types.SimpleNamespace(_openai_error=lambda *a, **k: None)
        return str(self._fn(obj, types.SimpleNamespace(), permission="status", _api_server=api))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
