"""twin for agent/auxiliary_client.py:_get_cached_client."""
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
    PY_FN = "_get_cached_client"
    C_FN = "*auxc_cache_get_hit_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_key = mod._client_cache_key
        saved = dict(mod._client_cache)
        class _Fake:
            def __init__(self, tag):
                self.tag = tag
        try:
            mod._client_cache_key = lambda *a, **kw: fx.get("key")
            mod._client_cache.clear()
            for e in fx.get("entries") or []:
                mod._client_cache[e["key"]] = (_Fake(e["client"]), e.get("client"), None)
            r = self._fn("prov", "model")
            if r is None or r[0] is None:
                return "miss"
            return getattr(r[0], "tag", "?")
        finally:
            mod._client_cache_key = saved_key
            mod._client_cache.clear()
            mod._client_cache.update(saved)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
