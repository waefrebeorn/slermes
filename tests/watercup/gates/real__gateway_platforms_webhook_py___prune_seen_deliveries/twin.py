"""twin for gateway/platforms/webhook.py:_prune_seen_deliveries."""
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
    PY_FN = "_prune_seen_deliveries"
    C_FN = "_prune_seen_deliveries"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_prune_seen_deliveries" in vars(_v):
                if getattr(_v, "__abstractmethods__", None):
                    continue
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj._seen_deliveries = {}
        obj._seen_deliveries_next_prune_at = 1e18
        obj._idempotency_ttl = 60.0
        try:
            r = obj._prune_seen_deliveries(fx.get("now") or 0.0)
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
