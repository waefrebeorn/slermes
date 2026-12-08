"""twin for gateway/control_socket.py:_fallback_socket_path."""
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
    PY_FN = "_fallback_socket_path"
    C_FN = "_fallback_socket_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(Path(fx.get("home") or "h")).name)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
