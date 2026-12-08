"""twin for tools/read_extract.py:extract_document_bytes."""
import io
import json
import os
import sys
import tempfile
import threading
import types
import zipfile
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/read_extract.py"
    PY_FN = "extract_document_bytes"
    C_FN = "extract_document_bytes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn(b"x", fx.get("path") or "x.zzz")
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
