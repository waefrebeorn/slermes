"""twin for tools/environments/docker.py:_cgroup_limits_available."""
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
    PY_FN = "_cgroup_limits_available"
    C_FN = "_cgroup_limits_available"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_cgroup_limits_ok", None)
        try:
            mod._cgroup_limits_ok = True
            return str(self._fn(fx.get("image") or "x"))
        finally:
            mod._cgroup_limits_ok = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
