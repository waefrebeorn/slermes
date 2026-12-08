"""twin for hermes_cli/web_server.py:auth_middleware."""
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
    PY_FN = "auth_middleware"
    C_FN = "auth_middleware"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = types.SimpleNamespace(url=types.SimpleNamespace(path=fx.get("path") or "/api/sessions"), state=types.SimpleNamespace(), app=types.SimpleNamespace(state=types.SimpleNamespace(auth_required=False)), headers={}, query_params={})
        async def _next(r):
            return types.SimpleNamespace(status_code=200)
        r = asyncio.run(self._fn(req, _next))
        return str(getattr(r, "status_code", type(r).__name__))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
