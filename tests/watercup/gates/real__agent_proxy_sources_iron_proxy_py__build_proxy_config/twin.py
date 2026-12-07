"""twin for agent/proxy_sources/iron_proxy.py:build_proxy_config."""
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
    PY_FN = "build_proxy_config"
    C_FN = "build_proxy_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        base = Path(tempfile.mkdtemp())
        r = self._fn(mappings=[], ca_cert=base / "ca.crt", ca_key=base / "ca.key")
        return "keys:%d" % len(r) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
