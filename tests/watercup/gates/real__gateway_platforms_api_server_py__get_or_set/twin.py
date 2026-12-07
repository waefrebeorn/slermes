"""twin for gateway/platforms/api_server.py:_get_or_set."""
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
    PY_FN = "_get_or_set"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import asyncio as _aio
        import time as _time
        from collections import OrderedDict
        mod = self._mod
        cache = object.__new__(mod._IdempotencyCache)
        cache._store = OrderedDict()
        if fx.get("hit"):
            cache._store[fx.get("key")] = {"resp": "CACHED", "fp": fx.get("fingerprint"), "ts": fx.get("now")}
        elif fx.get("fp_mismatch"):
            cache._store[fx.get("key")] = {"resp": "STALE", "fp": "other-fp", "ts": fx.get("now")}
        cache._ttl = 300
        cache._max = 1000
        cache._inflight = {}
        async def _compute():
            return "COMPUTED"
        saved_time = _time.time
        try:
            _time.time = lambda: fx.get("now")
            r = _aio.run(cache.get_or_set(fx.get("key"), fx.get("fingerprint"), _compute))
            return str(r)
        finally:
            _time.time = saved_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
