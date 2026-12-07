"""twin for agent/proxy_sources/iron_proxy.py:merge_mappings."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "merge_mappings"
    C_FN = "merge_mappings"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(existing=[], discovered=[])
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
