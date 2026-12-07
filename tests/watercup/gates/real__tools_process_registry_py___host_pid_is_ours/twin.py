"""twin for tools/process_registry.py:_host_pid_is_ours."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "_host_pid_is_ours"
    C_FN = "_host_pid_is_ours"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        saved_alive = cls.__dict__.get("_is_host_pid_alive")
        try:
            cls._is_host_pid_alive = staticmethod(lambda pid: False)
            return str(cls._host_pid_is_ours(fx.get("pid") or 123, fx.get("expected_start")))
        finally:
            if saved_alive is not None:
                cls._is_host_pid_alive = saved_alive

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
