"""twin for hermes_cli/web_server.py:_require_token."""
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
    PY_FN = "_require_token"
    C_FN = "_require_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = types.SimpleNamespace(state=types.SimpleNamespace(), app=types.SimpleNamespace(state=types.SimpleNamespace(auth_required=False)), headers={})
        try:
            r = self._fn(req)
            return str(r)
        except BaseException as exc:
            return "exc:%s:%s" % (type(exc).__name__, getattr(exc, "status_code", ""))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
