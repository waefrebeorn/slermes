"""twin for gateway/pairing.py:_purge_allowlist_entries."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/pairing.py"
    PY_FN = "_purge_allowlist_entries"
    C_FN = "_purge_allowlist_entries"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("entries") or "*", fx.get("platform") or "telegram", fx.get("user_id") or "u1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
