"""twin for hermes_cli/auth.py:_load_provider_state."""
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
    PY_FN = "_load_provider_state"
    C_FN = "_load_provider_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        store = {"providers": {"nous": {"label": "L1"}}}
        r = self._fn(store, fx.get("provider_id") or "nous")
        return str((r or {}).get("label")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
