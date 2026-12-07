"""twin for gateway/platforms/api_server.py:_release_pending_api_work."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_release_pending_api_work"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        adapter = types.SimpleNamespace(_pending_agent_requests=int(fx.get("initial") or 0))
        reservation = {"active": bool(fx.get("active"))}
        mod._release_pending_api_work(adapter, reservation)
        return "%d|%s" % (adapter._pending_agent_requests, reservation.get("active"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
