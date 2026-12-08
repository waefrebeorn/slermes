"""twin for tools/read_extract.py:_needs_ocr_warning."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/read_extract.py"
    PY_FN = "_needs_ocr_warning"
    C_FN = "_needs_ocr_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("path") or "x.pdf", fx.get("pages") or [1]))[:60]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
