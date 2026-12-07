"""twin for agent/proxy_sources/iron_proxy.py:ensure_audit_log."""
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
    PY_FN = "ensure_audit_log"
    C_FN = "ensure_audit_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        target = Path(tempfile.mkdtemp()) / "audit.log"
        self._fn(target)
        return str(target.exists())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
