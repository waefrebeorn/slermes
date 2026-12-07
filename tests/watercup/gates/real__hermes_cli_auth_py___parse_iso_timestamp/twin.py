"""twin for hermes_cli/auth.py:_parse_iso_timestamp."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "_parse_iso_timestamp"
    C_FN = "_parse_iso_timestamp"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(fx.get("text") or "2026-01-01T00:00:00Z")
        if r is None:
            return "None"
        return r.isoformat() if hasattr(r, "isoformat") else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
