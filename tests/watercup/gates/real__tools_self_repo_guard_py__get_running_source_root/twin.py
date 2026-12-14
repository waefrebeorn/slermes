"""twin for tools/self_repo_guard.py:get_running_source_root."""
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
    PY_FN = "get_running_source_root"
    C_FN = "get_running_source_root"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod.project_root_str = lambda: "zz-nonexistent-root-xyz"
        return str(self._fn())


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
