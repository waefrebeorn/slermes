"""twin for gateway/control_socket.py:_start_posix."""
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
    PY_FN = "_start_posix"
    C_FN = "_start_posix"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("GatewayControlServer")
        if owner_cls is None:
            return "noclass"
        obj = owner_cls(Path(tempfile.mkdtemp(prefix="gw-posix-")))
        async def _fake_bind(bind_path, pointer_file):
            return bind_path
        obj._bind_posix = _fake_bind
        try:
            r = asyncio.run(obj._start_posix())
        finally:
            if obj._request_dispatch is not None:
                obj._request_dispatch.close()
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
