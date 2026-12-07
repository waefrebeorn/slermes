"""twin for gateway/hosted_rooms.py:upsert_room_link_record."""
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
    PY_FN = "upsert_room_link_record"
    C_FN = "upsert_room_link_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        store = types.SimpleNamespace()
        try:
            r = self._fn(store, placement="p", record={}, max_links=10)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
