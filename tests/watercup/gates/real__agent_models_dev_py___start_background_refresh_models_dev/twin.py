"""twin for agent/models_dev.py:_start_background_refresh_models_dev."""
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
    PY_FN = "_start_background_refresh_models_dev"
    C_FN = "_start_background_refresh_models_dev"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import time as _time
        saved_retry = getattr(mod, "_models_dev_retry_after", None)
        try:
            if hasattr(mod, "_models_dev_retry_after"):
                mod._models_dev_retry_after = _time.time() + 9999
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if hasattr(mod, "_models_dev_retry_after"):
                mod._models_dev_retry_after = saved_retry

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
