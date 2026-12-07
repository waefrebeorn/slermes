"""twin for agent/models_dev.py:_confirm_cache_not_modified."""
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
    PY_FN = "_confirm_cache_not_modified"
    C_FN = "_confirm_cache_not_modified"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_cache = getattr(mod, "_models_dev_cache", None)
        saved_retry = getattr(mod, "_models_dev_retry_after", None)
        saved_time = getattr(mod, "_models_dev_cache_time", None)
        try:
            if hasattr(mod, "_models_dev_cache"):
                mod._models_dev_cache = {}
            if hasattr(mod, "_models_dev_retry_after"):
                mod._models_dev_retry_after = 0
            r = self._fn(where="test")
            return "retry:%s" % bool(getattr(mod, "_models_dev_retry_after", 0))
        finally:
            if hasattr(mod, "_models_dev_cache"):
                mod._models_dev_cache = saved_cache
            if hasattr(mod, "_models_dev_retry_after"):
                mod._models_dev_retry_after = saved_retry
            if hasattr(mod, "_models_dev_cache_time"):
                mod._models_dev_cache_time = saved_time

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
