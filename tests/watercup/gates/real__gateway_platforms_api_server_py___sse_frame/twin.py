"""twin for gateway/platforms/api_server.py:_sse_frame."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_sse_frame"
    C_FN = "gw_apis_sse_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        ev = fx.get("event")
        has_id = fx.get("id") is not None
        r = self._fn(fx.get("data"), event=ev, ensure_ascii=bool(fx.get("ensure_ascii", True)), id=fx.get("id") if has_id else None)
        return r.decode("utf-8")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
