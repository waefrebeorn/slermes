"""twin for gateway/stream_consumer.py:_mark_skip_redundant_finalize."""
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
    PY_FN = "_mark_skip_redundant_finalize"
    C_FN = "_mark_skip_redundant_finalize"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_mark_skip_redundant_finalize" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._last_sent_text = ""
        obj._accumulated = ""
        obj.cfg = types.SimpleNamespace(cursor="")
        try:
            r = obj._mark_skip_redundant_finalize()
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
