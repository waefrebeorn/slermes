"""twin for gateway/platforms/api_server.py:_reserve_pending_api_work."""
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
    PY_FN = "_reserve_pending_api_work"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        adapter = types.SimpleNamespace(_pending_agent_requests=int(fx.get("initial") or 0))
        with mod._reserve_pending_api_work(adapter) as reservation:
            during = adapter._pending_agent_requests
        return "active=%s|during=%d|after=%d" % (reservation.get("active"), during, adapter._pending_agent_requests)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
