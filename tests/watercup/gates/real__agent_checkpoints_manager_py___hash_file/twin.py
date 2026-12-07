"""twin for agent/checkpoints/manager.py:_hash_file."""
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
    PY_FN = "_hash_file"
    C_FN = "_hash_file"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        target = Path(tempfile.mkdtemp()) / "f.txt"
        target.write_text(fx.get("content") or "abc")
        r = self._fn(target)
        return "len:%d" % len(r) if r else "None"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
