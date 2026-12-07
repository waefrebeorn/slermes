"""twin for agent/auxiliary_client.py:shutdown_cached_clients."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "shutdown_cached_clients"
    C_FN = "shutdown_cached_clients"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        saved_cache = dict(mod._client_cache)
        saved_close = mod._close_cached_client
        try:
            mod._client_cache.clear()
            mod._client_cache["k1"] = ("client1", "model", None)
            mod._close_cached_client = lambda client, close_async=False: calls.append((client, close_async))
            self._fn()
            return "%d|%d" % (len(calls), len(mod._client_cache))
        finally:
            mod._close_cached_client = saved_close
            mod._client_cache.clear()
            mod._client_cache.update(saved_cache)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
