"""twin for gateway/control_socket.py:_handle_connection."""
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
    PY_FN = "_handle_connection"
    C_FN = "_handle_connection"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._handlers = {}
        obj.private_handlers = {}
        obj.resolve_handler = None
        obj._home = Path("h")
        class _Disp:
            async def dispatch(self, fn, raw, peer):
                return fn(raw, peer)
        obj._request_dispatch = _Disp()
        class _Reader:
            async def readline(self):
                return b'{"verb": "nope"}\n'
        class _Writer:
            writes = []
            closed = False
            def write(self, data):
                type(self).writes.append(data)
            async def drain(self):
                return None
            def close(self):
                type(self).closed = True
        w = _Writer()
        asyncio.run(obj._handle_connection(_Reader(), w))
        d = json.loads(w.writes[0]) if w.writes else {}
        return "%d:%s:%s" % (len(w.writes), w.closed, d.get("ok"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
