"""twin for gateway/control_socket.py:handle_request_line."""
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
    PY_FN = "handle_request_line"
    C_FN = "handle_request_line"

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
        r = obj.handle_request_line(b'{"verb": "nope", "id": 7}')
        d = json.loads(r)
        return "%s:%s:%s" % (d.get("ok"), d.get("error"), d.get("id"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
