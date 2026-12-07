"""twin for gateway/status.py:normalize_updated_at."""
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
    PY_FN = "normalize_updated_at"
    C_FN = "normalize_updated_at"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        from datetime import datetime as _dt, timezone as _tz
        saved_dt = mod.datetime
        class _FakeDt(_dt):
            @classmethod
            def now(cls, tz=None):
                return _dt(2026, 6, 1, tzinfo=_tz.utc)
        try:
            mod.datetime = _FakeDt
            r = self._fn(fx.get("value"))
            return r if r else "none"
        finally:
            mod.datetime = saved_dt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
