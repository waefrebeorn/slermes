"""twin for agent/lsp/client.py:_send_notification."""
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
    PY_FN = "_send_notification"
    C_FN = "_send_notification"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_send_notification" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        sent = []
        async def _write(msg):
            sent.append(msg)
        obj = object.__new__(owner_cls)
        obj._require_open = lambda method: None
        obj._write = _write
        obj.server_id = "s1"
        asyncio.run(obj._send_notification(fx.get("method") or "initialized", {}))
        return "sent:%d" % len(sent)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
