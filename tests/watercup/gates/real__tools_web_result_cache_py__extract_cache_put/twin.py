"""twin for tools/web_result_cache.py:extract_cache_put."""
import importlib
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
    PY_FN = "extract_cache_put"
    C_FN = "extract_cache_put"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cache_root = Path(tempfile.mkdtemp(prefix="ve-put-"))
        self._mod._cache_dir = lambda: cache_root
        self._mod._cacheable = lambda url: True
        r = self._fn(fx.get("url") or "https://example.com/a", "page body", "Title")
        return str(r)


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
