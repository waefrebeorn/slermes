"""twin for hermes_cli/web_server.py:host_header_middleware."""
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
    PY_MODULE = "hermes_cli/web_server.py"
    PY_FN = "host_header_middleware"
    C_FN = "host_header_middleware"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod.app.state.bound_host = "127.0.0.1"
        req = types.SimpleNamespace(headers={"host": "evil.example"}, url=types.SimpleNamespace(path="/api/status"))
        async def _next(r):
            return types.SimpleNamespace(status_code=200)
        r = asyncio.run(self._fn(req, _next))
        return str(getattr(r, "status_code", type(r).__name__))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
