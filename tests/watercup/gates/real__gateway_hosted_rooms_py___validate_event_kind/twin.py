"""twin for gateway/hosted_rooms.py:_validate_event_kind."""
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
    PY_FN = "_validate_event_kind"
    C_FN = "_validate_event_kind"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        kind = fx.get("kind") or "room.disbanded"
        try:
            return str(self._fn(kind))
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
