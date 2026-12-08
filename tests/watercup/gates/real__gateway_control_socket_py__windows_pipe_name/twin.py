"""twin for gateway/control_socket.py:windows_pipe_name."""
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
    PY_MODULE = "gateway/control_socket.py"
    PY_FN = "windows_pipe_name"
    C_FN = "windows_pipe_name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(Path(fx.get("home") or "h"))
        prefix = chr(92) * 2 + "." + chr(92) + "pipe" + chr(92) + "hermes-gateway-"
        return str(r.startswith(prefix) and len(r) == len(prefix) + 16)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
