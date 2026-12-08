"""twin for tools/web_result_cache.py:_is_cache_exempt_host."""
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
    PY_FN = "_is_cache_exempt_host"
    C_FN = "_is_cache_exempt_host"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._web_config = lambda: {"cache_exempt_hosts": ["staging.example.com"]}
        return str(self._fn(fx.get("url") or "https://staging.example.com/x"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
