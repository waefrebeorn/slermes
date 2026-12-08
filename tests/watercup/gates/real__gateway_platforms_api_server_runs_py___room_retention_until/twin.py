"""twin for gateway/platforms/api_server_runs.py:_room_retention_until."""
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
    PY_FN = "_room_retention_until"
    C_FN = "_room_retention_until"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        req = {self._mod._ROOM_RETENTION_REQUEST_KEY: fx.get("value") or 42.5}
        return str(self._fn(req))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
