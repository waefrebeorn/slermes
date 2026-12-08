"""twin for gateway/stream_consumer.py:_record_turn_final_payload."""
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
    PY_FN = "_record_turn_final_payload"
    C_FN = "_record_turn_final_payload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_record_turn_final_payload" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._turn_split_delivery = False
        obj._stream_ledger = ""
        obj._display_payload = lambda t: t
        try:
            r = obj._record_turn_final_payload(fx.get("text") or "hi")
            return str(getattr(obj, "_delivered_final_text", ""))
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
