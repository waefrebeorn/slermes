"""twin for tools/web_result_cache.py:ttl_seconds."""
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
    PY_FN = "ttl_seconds"
    C_FN = "ttl_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._web_config = lambda: {"cache_ttl_minutes": fx.get("minutes") or 5}
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
