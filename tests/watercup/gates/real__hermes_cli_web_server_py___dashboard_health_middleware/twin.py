"""twin for hermes_cli/web_server.py:_dashboard_health_middleware."""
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
    PY_FN = "_dashboard_health_middleware"
    C_FN = "_dashboard_health_middleware"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = types.SimpleNamespace(url=types.SimpleNamespace(path="/api/status"))
        async def _next(r):
            return types.SimpleNamespace(status_code=500)
        r = asyncio.run(self._fn(req, _next))
        n = self._mod.DASHBOARD_HEALTH.snapshot().get("recent_unhandled_errors")
        return "%s:%s" % (r.status_code, n)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
