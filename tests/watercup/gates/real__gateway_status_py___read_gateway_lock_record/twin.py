"""twin for gateway/status.py:_read_gateway_lock_record."""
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
    PY_FN = "_read_gateway_lock_record"
    C_FN = "_read_gateway_lock_record"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile, json as _json
        td = Path(tempfile.mkdtemp())
        p = td / "gateway.lock"
        if fx.get("file_exists"):
            p.write_text(_json.dumps({"pid": fx.get("pid")}))
        saved = mod._get_gateway_lock_path
        try:
            mod._get_gateway_lock_path = lambda pid_path=None: p
            r = self._fn()
            return str(r.get("pid")) if isinstance(r, dict) and r.get("pid") is not None else "none"
        finally:
            mod._get_gateway_lock_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
