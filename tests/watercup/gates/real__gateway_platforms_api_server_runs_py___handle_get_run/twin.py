"""twin for gateway/platforms/api_server_runs.py:_handle_get_run."""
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
    PY_FN = "_handle_get_run"
    C_FN = "_handle_get_run"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._load_owned_run = lambda self_, request, _api_server, permission, active_fallback: ("r1", {"status": "running"}, None, None, None)
        obj = types.SimpleNamespace()
        api = types.SimpleNamespace(_openai_error=lambda *a, **k: None)
        self._mod.web = types.SimpleNamespace(json_response=lambda data=None, status=200: types.SimpleNamespace(status=status))
        r = asyncio.run(self._fn(obj, types.SimpleNamespace(), _api_server=api))
        return str(getattr(r, "status", type(r).__name__))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
