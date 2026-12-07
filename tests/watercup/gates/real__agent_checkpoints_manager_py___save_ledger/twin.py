"""twin for agent/checkpoints/manager.py:_save_ledger."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/checkpoints/manager.py"
    PY_FN = "_save_ledger"
    C_FN = "_save_ledger"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        base = Path(tempfile.mkdtemp())
        store = base / "store"
        r = self._fn(store, fx.get("dir_hash") or "hash1", {})
        ledger_path = self._mod._ledger_path(store, fx.get("dir_hash") or "hash1")
        return "exists" if Path(ledger_path).exists() else "returned"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
