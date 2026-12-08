"""twin for hermes_cli/web_server.py:_plugin_api_runtime_gate."""
import asyncio
import contextlib
import importlib
import io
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "_plugin_api_runtime_gate"
    C_FN = "_plugin_api_runtime_gate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = types.SimpleNamespace(scope={"type": "http", "path": "/api/status", "headers": []}, state=types.SimpleNamespace(), app=types.SimpleNamespace(state=types.SimpleNamespace(auth_required=False)), headers={}, query_params={}, url=types.SimpleNamespace(path="/api/status"))
        async def _next(r):
            return types.SimpleNamespace(status_code=200)
        r = asyncio.run(self._fn(req, _next))
        return str(getattr(r, "status_code", type(r).__name__))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
