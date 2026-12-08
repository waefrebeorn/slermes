"""twin for gateway/platforms/webhook.py:_render_delivery_extra."""
import asyncio
import json
import os
import sys
import tempfile
import threading
import types
from collections import deque
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/webhook.py"
    PY_FN = "_render_delivery_extra"
    C_FN = "_render_delivery_extra"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_render_delivery_extra" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._render_prompt = lambda *a, **kw: "rendered"
        try:
            r = obj._render_delivery_extra(fx.get("extra") or {"k": "v"}, fx.get("payload") or {})
            return json.dumps(r, sort_keys=True)[:60] if isinstance(r, dict) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
