"""twin for tools/registry.py:_discovery_cache_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/registry.py"
    PY_FN = "_discovery_cache_path"
    C_FN = "_discovery_cache_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        p = str(self._fn())
        return p.replace("\\", "/").rstrip("/").split("/")[-1]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
