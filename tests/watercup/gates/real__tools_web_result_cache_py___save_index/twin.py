"""twin for tools/web_result_cache.py:_save_index."""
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
    PY_FN = "_save_index"
    C_FN = "_save_index"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cache_root = Path(tempfile.mkdtemp(prefix="ve-saveidx-"))
        self._mod._cache_dir = lambda: cache_root
        self._fn({"k": {"fetched_at": 1}})
        p = cache_root / "extract-index.json"
        return str(sorted(json.loads(p.read_text(encoding="utf-8")).keys())) if p.exists() else "missing"


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
