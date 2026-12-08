"""twin for gateway/run.py:_warn_if_docker_media_delivery_is_risky."""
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
    PY_MODULE = "gateway/run.py"
    PY_FN = "_warn_if_docker_media_delivery_is_risky"
    C_FN = "_warn_if_docker_media_delivery_is_risky"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ.pop("TERMINAL_ENV", None)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_warn_if_docker_media_delivery_is_risky" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        try:
            r = obj._warn_if_docker_media_delivery_is_risky()
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
