"""twin for tools/self_repo_guard.py:detect_self_repo_git_mutation."""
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
    PY_MODULE = "tools/self_repo_guard.py"
    PY_FN = "detect_self_repo_git_mutation"
    C_FN = "detect_self_repo_git_mutation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("command") or "", fx.get("cwd") or ".", Path(fx.get("root") or "repo")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
