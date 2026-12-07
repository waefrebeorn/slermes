"""twin for gateway/run.py:_resolve_progress_thread_id."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_resolve_progress_thread_id"
    C_FN = "gw_resolve_progress_thread_id"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from gateway.config import Platform as _Platform
        plat = _Platform[fx.get("platform") or "LOCAL"] if fx.get("is_enum") else (fx.get("platform") or "")
        return self._fn(plat, fx.get("source"), fx.get("event")) or ""

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
