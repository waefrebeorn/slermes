"""twin for gateway/status.py:_validated_scoped_lock_gateway_owner."""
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
    PY_FN = "_validated_scoped_lock_gateway_owner"
    C_FN = "_validated_scoped_lock_gateway_owner"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_looks = mod._record_looks_like_gateway
        saved_getpid = _os.getpid
        calls = []
        def _fake_looks(record):
            calls.append("looks")
            return bool(fx.get("looks_gateway"))
        try:
            mod._record_looks_like_gateway = _fake_looks
            _os.getpid = lambda: 9999
            rec = dict(fx.get("record") or {})
            r = self._fn(rec)
            stage = "looks" if not fx.get("looks_gateway") else ("looks,pid" if rec.get("pid") == 9999 else "looks,pid,start")
            return "%s|%s" % (r if r is not None else "none", stage)
        finally:
            mod._record_looks_like_gateway = saved_looks
            _os.getpid = saved_getpid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
