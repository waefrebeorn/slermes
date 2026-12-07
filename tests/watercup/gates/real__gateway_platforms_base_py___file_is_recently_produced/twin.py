"""twin for gateway/platforms/base.py:_file_is_recently_produced."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_file_is_recently_produced"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import time as _time_mod
        d = Path(tempfile.mkdtemp(prefix="wc_recent_"))
        p = d / "f.txt"
        if not fx.get("missing"):
            p.write_text("x", encoding="utf-8")
            ts = _time_mod.time() - float(fx.get("age") or 0.0)
            os.utime(p, (ts, ts))
        return "1" if self._fn(p, float(fx.get("window") or 0.0)) else "0"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
