"""twin for tools/web_result_cache.py:_load_index."""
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
    PY_FN = "_load_index"
    C_FN = "_load_index"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._cache_dir = lambda: Path(tempfile.mkdtemp(prefix="ve-idx-"))
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
