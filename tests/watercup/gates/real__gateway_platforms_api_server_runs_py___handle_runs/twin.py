"""twin for gateway/platforms/api_server_runs.py:_handle_runs."""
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
    PY_MODULE = "gateway/platforms/api_server_runs.py"
    PY_FN = "_handle_runs"
    C_FN = "_handle_runs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        obj = types.SimpleNamespace(_parse_session_key_header=lambda req: (None, None))
        class _Req:
            headers = {}
            async def json(self):
                raise ValueError("bad json")
        api = types.SimpleNamespace(_openai_error=lambda *a, **k: (a, k))
        self._mod._json_error = lambda _oe, message, status=200, **k: types.SimpleNamespace(status=status)
        try:
            r = asyncio.run(self._fn(obj, _Req(), _api_server=api))
            return str(getattr(r, "status", type(r).__name__))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
