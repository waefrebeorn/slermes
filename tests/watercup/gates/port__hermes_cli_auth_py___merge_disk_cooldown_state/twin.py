"""twin for hermes_cli/auth.py:_merge_disk_cooldown_state."""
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
    PY_FN = "_merge_disk_cooldown_state"
    C_FN = "_merge_disk_cooldown_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        entry = fx.get("entry") or {"label": "E1"}
        r = self._fn(entry, fx.get("disk_entry"), fx.get("provider_id") or "nous")
        return "same" if r is entry else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
