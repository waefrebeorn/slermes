"""twin for gateway/relay/ws_transport.py:go_dormant."""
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
    PY_FN = "go_dormant"
    C_FN = "go_dormant"

    def call(self, inp, inputs, idx=0):
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "go_dormant" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._ws = None
        try:
            r = asyncio.run(obj.go_dormant())
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
