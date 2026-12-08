"""twin for gateway/platforms/api_server_runs.py:_uses_room_run_auth."""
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
    PY_FN = "_uses_room_run_auth"
    C_FN = "_uses_room_run_auth"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_room_grant_token=lambda req: "tok")
        req = types.SimpleNamespace(path=fx.get("path") or "/v1/runs")
        return str(self._fn(obj, req))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
