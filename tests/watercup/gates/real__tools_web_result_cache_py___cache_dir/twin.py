"""twin for tools/web_result_cache.py:_cache_dir."""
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
    PY_FN = "_cache_dir"
    C_FN = "_cache_dir"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cache_root = Path(tempfile.mkdtemp(prefix="ve-cache-"))
        hc = importlib.import_module("hermes_constants")
        hc.get_hermes_dir = lambda sub, fb: cache_root / sub
        r = self._fn()
        return "/".join(Path(r).parts[-2:]) if r else "none"


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
