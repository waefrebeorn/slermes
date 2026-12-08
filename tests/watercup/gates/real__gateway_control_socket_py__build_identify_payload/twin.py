"""twin for gateway/control_socket.py:build_identify_payload."""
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
    PY_FN = "build_identify_payload"
    C_FN = "build_identify_payload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn()
        return ",".join(sorted(r.keys()))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
