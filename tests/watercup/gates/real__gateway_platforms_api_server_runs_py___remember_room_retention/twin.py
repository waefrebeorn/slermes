"""twin for gateway/platforms/api_server_runs.py:_remember_room_retention."""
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
    PY_FN = "_remember_room_retention"
    C_FN = "_remember_room_retention"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = {}
        self._fn(req, fx.get("claims") or {})
        key = self._mod._ROOM_RETENTION_REQUEST_KEY
        return str(req.get(key))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
