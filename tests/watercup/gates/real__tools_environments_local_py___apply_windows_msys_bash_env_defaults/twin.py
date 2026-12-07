"""twin for tools/environments/local.py:_apply_windows_msys_bash_env_defaults."""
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
    PY_MODULE = "tools/environments/local.py"
    PY_FN = "_apply_windows_msys_bash_env_defaults"
    C_FN = "_apply_windows_msys_bash_env_defaults"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        env = {}
        try:
            r = self._fn(env)
            return str(env.get("MSYS_NO_PATHCONV"))
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
