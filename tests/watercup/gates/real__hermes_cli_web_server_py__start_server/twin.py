"""twin for hermes_cli/web_server.py:start_server."""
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
    PY_FN = "start_server"
    C_FN = "start_server"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._start_server_runtime = lambda *a, **k: 7
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
