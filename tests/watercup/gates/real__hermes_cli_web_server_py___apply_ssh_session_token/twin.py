"""twin for hermes_cli/web_server.py:_apply_ssh_session_token."""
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
    PY_FN = "_apply_ssh_session_token"
    C_FN = "_apply_ssh_session_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._fn(fx.get("token") or "tok123")
        return str(self._mod._SESSION_TOKEN == (fx.get("token") or "tok123"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
