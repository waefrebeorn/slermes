"""twin for gateway/slash_commands.py:_handle_approve_command."""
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
    PY_MODULE = "gateway/slash_commands.py"
    PY_FN = "_handle_approve_command"
    C_FN = "_handle_approve_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        event = types.SimpleNamespace(get_command_args=lambda: fx.get("args") or "", source=types.SimpleNamespace())
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_approve_command" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._blocking_approval_or_stale = lambda *a, **kw: (None, "stale-reply", None)
        try:
            r = asyncio.run(obj._handle_approve_command(event))
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
