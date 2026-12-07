"""twin for gateway/platforms/api_server.py:_purge."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_purge"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import time as _time
        from collections import OrderedDict
        cache = object.__new__(mod._IdempotencyCache)
        cache._store = OrderedDict((k, {"ts": ts, "resp": None, "fp": ""}) for k, ts in (fx.get("entries") or []))
        cache._ttl = fx.get("ttl")
        cache._max = fx.get("max_items")
        cache._inflight = {}
        saved = _time.time
        try:
            _time.time = lambda: fx.get("now")
            cache._purge()
            return ",".join(cache._store.keys())
        finally:
            _time.time = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
