"""twin for gateway/control_socket.py:connection_made."""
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
    PY_FN = "connection_made"
    C_FN = "connection_made"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        fake = object()
        proto_cls = vars(self._mod).get("_PipeControlProtocol")
        if proto_cls is None:
            return "noclass"
        obj = object.__new__(proto_cls)
        obj._server = object.__new__(owner_cls)
        obj._buffer = bytearray()
        obj.connection_made(fake)
        return str(obj._transport is fake)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
