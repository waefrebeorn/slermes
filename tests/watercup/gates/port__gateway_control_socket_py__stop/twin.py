"""twin for gateway/control_socket.py:stop."""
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
    PY_FN = "stop"
    C_FN = "stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.ticket_store = None
        obj._server = None
        obj._pipe_server = None
        obj._request_dispatch = None
        obj._bind_path = None
        obj._pointer_file = None
        obj._fallback_root = None
        obj._file_identities = {}
        obj._home = Path("h")
        r = asyncio.run(obj.stop())
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
