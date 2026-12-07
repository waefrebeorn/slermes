"""twin for gateway/platforms/base.py:classify_send_error."""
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
    PY_FN = "classify_send_error"
    C_FN = "*gw_error_blob_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        exc = None
        if fx.get("exc_class"):
            cls = type(fx.get("exc_class"), (Exception,), {})
            exc = cls(fx.get("exc_str") or "")
        return self._fn(exc, fx.get("error_text") or "")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
