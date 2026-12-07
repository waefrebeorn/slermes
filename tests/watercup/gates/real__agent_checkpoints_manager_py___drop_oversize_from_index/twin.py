"""twin for agent/checkpoints/manager.py:_drop_oversize_from_index."""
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
    PY_FN = "_drop_oversize_from_index"
    C_FN = "_drop_oversize_from_index"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_drop_oversize_from_index" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        obj = object.__new__(owner_cls)
        obj.max_file_size_mb = 0
        base = Path(tempfile.mkdtemp())
        r = obj._drop_oversize_from_index(base / "store", str(base), base / "index")
        return str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
