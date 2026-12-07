"""twin for agent/auxiliary_client.py:cleanup_stale_async_clients."""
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
    PY_FN = "cleanup_stale_async_clients"
    C_FN = "cleanup_stale_async_clients"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        calls = []
        class _Loop:
            def __init__(self, closed):
                self._closed = closed
            def is_closed(self):
                return self._closed
        saved_cache = dict(mod._client_cache)
        saved_close = mod._close_cached_client
        try:
            mod._client_cache.clear()
            mod._client_cache["stale"] = ("c1", "m", _Loop(True))
            mod._client_cache["live"] = ("c2", "m", _Loop(False))
            mod._close_cached_client = lambda client, close_async=False: calls.append(client)
            self._fn()
            return ",".join(sorted(mod._client_cache.keys()))
        finally:
            mod._close_cached_client = saved_close
            mod._client_cache.clear()
            mod._client_cache.update(saved_cache)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
