"""twin for agent/models_dev.py:_note_refresh_failure."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/models_dev.py"
    PY_FN = "_note_refresh_failure"
    C_FN = "_note_refresh_failure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_retry = getattr(mod, "_models_dev_retry_after", None)
        try:
            if hasattr(mod, "_models_dev_retry_after"):
                mod._models_dev_retry_after = 0
            self._fn(RuntimeError("boom"), where="test")
            return "armed" if getattr(mod, "_models_dev_retry_after", 0) > 0 else "stuck"
        finally:
            if hasattr(mod, "_models_dev_retry_after"):
                mod._models_dev_retry_after = saved_retry

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
