"""twin for agent/lsp/client.py:_handle_publish_diagnostics."""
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
    PY_FN = "_handle_publish_diagnostics"
    C_FN = "_handle_publish_diagnostics"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = vars(self._mod).get("LSPClient")
        if owner_cls is None:
            for _v in vars(self._mod).values():
                if isinstance(_v, type) and "_handle_publish_diagnostics" in vars(_v):
                    owner_cls = _v
                    break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._docs = {}
        obj._seed_first_push = False
        obj._push_counter = 0
        obj._push_event = asyncio.Event()
        r = obj._handle_publish_diagnostics(fx.get("params") or {"uri": "file:///x.py", "diagnostics": []})
        return "count:%d" % len(obj._docs)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
