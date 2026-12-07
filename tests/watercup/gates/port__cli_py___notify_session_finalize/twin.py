"""twin for cli.py:_notify_session_finalize."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "cli.py"
    PY_FN = "_notify_session_finalize"
    C_FN = "_notify_session_finalize"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn()
            return "returned" if r is None else str(r)[:40]
        except TypeError:
            try:
                r = self._fn(fx.get("session_id") or "s1")
                return "returned" if r is None else str(r)[:40]
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
