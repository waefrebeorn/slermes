"""twin for agent/lsp/client.py:start."""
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
    PY_FN = "start"
    C_FN = "start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "start" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._state = "idle"
        async def _boom():
            raise RuntimeError("spawn fail")
        obj._spawn = _boom
        try:
            r = asyncio.run(obj.start())
            return "returned:%s" % obj._state
        except Exception as exc:
            return "exc:%s|%s" % (type(exc).__name__, obj._state)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
