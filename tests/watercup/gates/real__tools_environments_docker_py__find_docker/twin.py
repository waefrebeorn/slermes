"""twin for tools/environments/docker.py:find_docker."""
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
    PY_MODULE = "tools/environments/docker.py"
    PY_FN = "find_docker"
    C_FN = "find_docker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_docker_executable", None)
        try:
            mod._docker_executable = fx.get("cached") or "/usr/bin/docker"
            return str(self._fn())
        finally:
            mod._docker_executable = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
