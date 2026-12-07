"""twin for gateway/relay/ws_transport.py:_handle_frame."""
import asyncio
import contextlib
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
    PY_MODULE = "gateway/relay/ws_transport.py"
    PY_FN = "_handle_frame"
    C_FN = "_handle_frame"

    def call(self, inp, inputs, idx=0):
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_handle_frame" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._passthrough_handler = None
        obj._inbound = None
        obj._interrupt_inbound_handler = None
        obj._ws = None
        try:
            r = asyncio.run(obj._handle_frame({"type": "nope"}))
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
