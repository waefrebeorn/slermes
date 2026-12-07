"""twin for gateway/hosted_rooms.py:peer_room_grant_is_current."""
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
    PY_FN = "peer_room_grant_is_current"
    C_FN = "peer_room_grant_is_current"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_reservation_grant", None)
        store = types.SimpleNamespace(hosted_room_peers=types.SimpleNamespace(peer_room_grant_is_current=lambda **kw: True))
        try:
            if saved is not None:
                mod._reservation_grant = lambda claims: claims
            return str(self._fn(store, placement="p", claims={}))
        finally:
            if saved is not None:
                mod._reservation_grant = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
