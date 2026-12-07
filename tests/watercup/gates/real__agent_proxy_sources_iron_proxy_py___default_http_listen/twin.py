"""twin for agent/proxy_sources/iron_proxy.py:_default_http_listen."""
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
    PY_FN = "_default_http_listen"
    C_FN = "_default_http_listen"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(int(fx.get("tunnel_port") or 8080))
        return ",".join(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
