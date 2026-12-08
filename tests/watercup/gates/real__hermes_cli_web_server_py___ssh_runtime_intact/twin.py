"""twin for hermes_cli/web_server.py:_ssh_runtime_intact."""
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
    PY_FN = "_ssh_runtime_intact"
    C_FN = "_ssh_runtime_intact"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._SSH_RUNTIME_MARKER = None
        self._mod._SSH_RUNTIME_PURELIB = None
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
