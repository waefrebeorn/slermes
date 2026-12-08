"""twin for gateway/hosted_room_driver.py:_timestamp."""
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
    PY_MODULE = "gateway/hosted_room_driver.py"
    PY_FN = "_timestamp"
    C_FN = "_timestamp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(lambda: 1000.0))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
