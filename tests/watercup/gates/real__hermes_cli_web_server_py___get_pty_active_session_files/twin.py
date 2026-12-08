"""twin for hermes_cli/web_server.py:_get_pty_active_session_files."""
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
    PY_FN = "_get_pty_active_session_files"
    C_FN = "_get_pty_active_session_files"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        app = types.SimpleNamespace(state=types.SimpleNamespace())
        r1 = self._fn(app)
        r2 = self._fn(app)
        return "%s:%d:%s" % (type(r1).__name__, len(r1), r1 is r2)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
