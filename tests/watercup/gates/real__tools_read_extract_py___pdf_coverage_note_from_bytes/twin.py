"""twin for tools/read_extract.py:_pdf_coverage_note_from_bytes."""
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
    PY_FN = "_pdf_coverage_note_from_bytes"
    C_FN = "_pdf_coverage_note_from_bytes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn(b"", fx.get("display") or "x.pdf")
        return "empty" if r == "" else str(r)[:40]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
