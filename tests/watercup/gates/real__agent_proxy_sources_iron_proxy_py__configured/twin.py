"""twin for agent/proxy_sources/iron_proxy.py:configured."""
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
    PY_FN = "configured"
    C_FN = "configured"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod).get("ProxyStatus")
        if cls is None:
            return "noclass"
        obj = cls()
        return str(obj.configured)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
