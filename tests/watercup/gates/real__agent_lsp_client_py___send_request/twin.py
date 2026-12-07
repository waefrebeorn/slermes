"""twin for agent/lsp/client.py:_send_request."""
import asyncio
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/lsp/client.py"
    PY_FN = "_send_request"
    C_FN = "_send_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_send_request" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._require_open = lambda method: None
        obj._pending = {}
        obj._next_id = 1
        async def _write(msg):
            fut = obj._pending.get(1)
            if fut is not None and not fut.done():
                fut.set_result("ok")
        obj._write = _write
        r = asyncio.run(obj._send_request(fx.get("method") or "initialize", {}))
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
