"""twin for tools/self_repo_guard.py:_is_within."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "approval/detection/self_repo_guard.py"
    PY_FN = "_is_within"
    C_FN = "_is_within"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(Path(fx.get("path") or "a/b"), Path(fx.get("root") or "a")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
