"""twin for gateway/control_socket.py:_home_hash."""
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
    PY_FN = "_home_hash"
    C_FN = "_home_hash"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(len(self._fn(Path(fx.get("home") or "h"))))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
