"""twin for gateway/control_socket.py:data_received."""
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
    PY_FN = "data_received"
    C_FN = "data_received"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        srv = object.__new__(owner_cls)
        srv._handlers = {}
        srv.private_handlers = {}
        srv.resolve_handler = None
        srv._home = Path("h")
        class _Fake:
            writes = []
            closed = False
            def write(self, data):
                type(self).writes.append(data)
            def close(self):
                type(self).closed = True
        fake = _Fake()
        proto_cls = vars(self._mod).get("_PipeControlProtocol")
        if proto_cls is None:
            return "noclass"
        obj = object.__new__(proto_cls)
        obj._server = srv
        obj._transport = fake
        obj._buffer = bytearray()
        obj.data_received(b'{"verb": "nope"}\n')
        d = json.loads(fake.writes[0]) if fake.writes else {}
        return "%d:%s:%s" % (len(fake.writes), fake.closed, d.get("ok"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
