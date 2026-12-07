"""twin for agent/agent_runtime_helpers.py:_iter_httpx_pools_with_owner."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "_iter_httpx_pools_with_owner"
    C_FN = "_iter_httpx_pools_with_owner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = list(self._fn(fx.get("http_client")))
        return "count:%d" % len(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
