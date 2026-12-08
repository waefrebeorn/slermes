"""twin for agent/model_metadata.py:_auth_headers."""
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
    PY_MODULE = "agent/model_metadata.py"
    PY_FN = "_auth_headers"
    C_FN = "_auth_headers"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("api_key") or "")
        return "count:%d" % len(r) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
