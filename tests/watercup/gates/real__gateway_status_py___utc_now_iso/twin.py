"""twin for gateway/status.py:_utc_now_iso."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/status.py"
    PY_FN = "_utc_now_iso"
    C_FN = "_utc_now_iso"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from datetime import datetime as _dt, timezone as _tz
        saved_dt = mod.datetime
        class _FakeDt:
            @classmethod
            def now(cls, tz=None):
                return _dt(2026, 1, 2, 3, 4, 5, tzinfo=_tz.utc)
        try:
            mod.datetime = _FakeDt
            return self._fn()
        finally:
            mod.datetime = saved_dt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
