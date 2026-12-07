"""twin for cron/scheduler.py:_usage_audit_path."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cron/scheduler.py"
    PY_FN = "_usage_audit_path"
    C_FN = "_usage_audit_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        mod = self._mod
        saved = getattr(mod, "_get_hermes_home", None)
        try:
            if saved is not None:
                mod._get_hermes_home = lambda: td
            return str(self._fn()).replace("\\", "/").replace(str(td).replace("\\", "/"), "TD")
        finally:
            if saved is not None:
                mod._get_hermes_home = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
