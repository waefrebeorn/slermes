"""twin for gateway/control_socket.py:_start_windows."""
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
    PY_FN = "_start_windows"
    C_FN = "_start_windows"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(Path(tempfile.mkdtemp(prefix="gw-win-")))
        try:
            r = asyncio.run(obj._start_windows())
        finally:
            if obj._pipe_server is not None:
                obj._pipe_server.close()
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
