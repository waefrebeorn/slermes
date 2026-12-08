"""twin for tools/web_result_cache.py:_entry_file_path."""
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
    PY_FN = "_entry_file_path"
    C_FN = "_entry_file_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cache_root = Path(tempfile.mkdtemp(prefix="ve-entry-"))
        self._mod._cache_dir = lambda: cache_root
        r = self._fn(fx.get("url") or "https://example.com/a", None, "")
        return "%s:%s" % (Path(r).name.startswith("example.com-"), str(r).endswith(".cache.md"))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
