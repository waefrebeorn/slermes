"""twin for agent/checkpoints/manager.py:_register_project."""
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
    PY_FN = "_register_project"
    C_FN = "_register_project"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        base = Path(tempfile.mkdtemp())
        store = base / "store"
        self._fn(store, str(base))
        meta = self._mod._project_meta_path(store, self._mod._project_hash(str(base)))
        return str(Path(meta).exists())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
