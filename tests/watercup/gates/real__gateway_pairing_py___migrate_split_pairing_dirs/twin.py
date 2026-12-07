"""twin for gateway/pairing.py:_migrate_split_pairing_dirs."""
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
    PY_FN = "_migrate_split_pairing_dirs"
    C_FN = "_migrate_split_pairing_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        base = Path(tempfile.mkdtemp())
        r = self._fn(home=base, active=base / "active")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
