"""twin for tools/process_registry.py:_oneshot_completion_wait_seconds."""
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
    PY_FN = "_oneshot_completion_wait_seconds"
    C_FN = "_oneshot_completion_wait_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        saved_cfg = getattr(cls, "_config_seconds", None)
        try:
            if saved_cfg is not None:
                cls._config_seconds = staticmethod(lambda key, default: float(fx.get("value") or 600.0))
            return str(cls._oneshot_completion_wait_seconds())
        finally:
            if saved_cfg is not None:
                cls._config_seconds = saved_cfg

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
