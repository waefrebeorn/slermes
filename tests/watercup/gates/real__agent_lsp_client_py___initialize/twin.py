"""twin for agent/lsp/client.py:_initialize."""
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
    PY_FN = "_initialize"
    C_FN = "_initialize"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_initialize" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.workspace_root = str(Path(tempfile.mkdtemp()))
        obj._init_options = {}
        obj._workspace_folders = lambda: []
        async def _req(method, params):
            return {"capabilities": {}}
        async def _notify(method, params):
            return None
        obj._send_request = _req
        obj._send_notification = _notify
        try:
            r = asyncio.run(obj._initialize())
            return "sync:%s" % getattr(obj, "_sync_kind", "?")
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
