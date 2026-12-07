"""twin for gateway/hosted_rooms.py:list_room_link_records."""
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
    PY_FN = "list_room_link_records"
    C_FN = "list_room_link_records"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        store = types.SimpleNamespace(hosted_room_peers=types.SimpleNamespace(list_room_link_records=lambda placement: []))
        r = self._fn(store, placement=types.SimpleNamespace())
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
