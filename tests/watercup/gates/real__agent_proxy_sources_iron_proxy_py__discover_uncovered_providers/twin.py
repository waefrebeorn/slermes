"""twin for agent/proxy_sources/iron_proxy.py:discover_uncovered_providers."""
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
    PY_FN = "discover_uncovered_providers"
    C_FN = "discover_uncovered_providers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(available_env_names=[])
        return "count:%d" % len(r) if isinstance(r, list) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
