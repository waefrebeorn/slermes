"""twin for gateway/hosted_rooms.py:probe_peer_room_reservation."""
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
    PY_FN = "probe_peer_room_reservation"
    C_FN = "probe_peer_room_reservation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        store = types.SimpleNamespace(hosted_room_peers=types.SimpleNamespace(probe_peer_room_reservation=lambda **kw: False))
        return str(self._fn(store, placement="p", room_id=fx.get("room_id") or "room-1", target_profile="p1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
