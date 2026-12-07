"""twin for gateway/hosted_rooms.py:request_room_stop."""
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
    PY_FN = "request_room_stop"
    C_FN = "request_room_stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        store = types.SimpleNamespace()
        try:
            r = self._fn(store, placement="p", room_id=fx.get("room_id") or "", expected_gateway_id="g1", expected_epoch=1)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
