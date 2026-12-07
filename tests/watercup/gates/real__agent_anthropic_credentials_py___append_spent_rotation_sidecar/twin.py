"""twin for agent/anthropic_credentials.py:_append_spent_rotation_sidecar."""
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
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "_append_spent_rotation_sidecar"
    C_FN = "_append_spent_rotation_sidecar"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        src = Path(tempfile.mkdtemp()) / "creds.json"
        src.write_text("{}", encoding="utf-8")
        try:
            r = self._fn(src, ["fp1"])
            return "returned" if r is None else "value"
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
