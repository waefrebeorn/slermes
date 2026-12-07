"""twin for agent/checkpoints/manager.py:_index_path."""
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
    PY_FN = "_index_path"
    C_FN = "_index_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        store = Path(tempfile.mkdtemp()) / "store"
        r = self._fn(store, fx.get("dir_hash") or "hash1")
        parts = Path(r).parts
        return "%s/%s" % (parts[-2], parts[-1])

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
