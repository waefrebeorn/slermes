"""twin for gateway/stream_consumer.py:_append_accumulated."""
import asyncio
import json
import os
import queue
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/stream_consumer.py"
    PY_FN = "_append_accumulated"
    C_FN = "_append_accumulated"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_append_accumulated" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._tool_progress_lines = []
        obj._tool_progress_active = False
        obj._accumulated = ""
        obj._stream_ledger = ""
        obj._ceiling_hit = False
        try:
            r = obj._append_accumulated(fx.get("text") or "ab")
            return str(obj._accumulated)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
