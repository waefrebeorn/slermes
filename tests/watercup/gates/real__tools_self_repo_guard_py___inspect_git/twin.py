"""twin for tools/self_repo_guard.py:_inspect_git."""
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
    PY_FN = "_inspect_git"
    C_FN = "_inspect_git"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("executable") or "git", fx.get("args") or [], Path(fx.get("cwd") or "."), fx.get("env") or {}, Path(fx.get("root") or "repo"), fx.get("depth") or 0))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
