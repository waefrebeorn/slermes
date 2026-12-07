"""twin for cron/scheduler.py:_is_fd_exhaustion."""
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
    PY_FN = "_is_fd_exhaustion"
    C_FN = "_is_fd_exhaustion"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import errno as _errno
        if fx.get("emfile"):
            exc = OSError(_errno.EMFILE, "too many open files")
        else:
            exc = ValueError("boom")
        return str(self._fn(exc))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
