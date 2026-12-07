"""twin for gateway/hosted_rooms.py:_canonical_json."""
import contextlib
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from functools import partial
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/hosted_rooms.py"
    PY_FN = "_canonical_json"
    C_FN = "_canonical_json"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn([{"b": 2, "a": 1}], label="x", max_bytes=4096))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
