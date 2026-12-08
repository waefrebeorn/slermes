"""twin for tools/web_result_cache.py:extract_cache_get."""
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
    PY_MODULE = "tools/web_result_cache.py"
    PY_FN = "extract_cache_get"
    C_FN = "extract_cache_get"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cache_root = Path(tempfile.mkdtemp(prefix="ve-get-"))
        self._mod._cache_dir = lambda: cache_root
        self._mod._cacheable = lambda url: True
        url = fx.get("url") or "https://example.com/a"
        put_mod = self._mod
        put_mod.extract_cache_put(url, "page body", "Title")
        r = self._fn(url)
        return "%s:%s:%s" % (r.get("content") if r else None, r.get("title") if r else None, r.get("cached") if r else None)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
