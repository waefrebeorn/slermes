"""twin for gateway/control_socket.py:start."""
import asyncio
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
    PY_MODULE = "gateway/control_socket.py"
    PY_FN = "start"
    C_FN = "start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(Path(tempfile.mkdtemp(prefix="gw-start-")))
        async def _fake_start():
            return True
        obj._start_windows = _fake_start
        r = asyncio.run(obj.start())
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
