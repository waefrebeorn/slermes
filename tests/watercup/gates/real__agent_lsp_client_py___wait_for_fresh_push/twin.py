"""twin for agent/lsp/client.py:_wait_for_fresh_push."""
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
    PY_FN = "_wait_for_fresh_push"
    C_FN = "_wait_for_fresh_push"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_wait_for_fresh_push" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._docs = {}
        obj._push_counter = 0
        try:
            r = asyncio.run(obj._wait_for_fresh_push(str(Path(tempfile.mkdtemp()) / "x.py"), 1, 0.01))
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
