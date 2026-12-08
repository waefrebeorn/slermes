"""twin for tools/read_extract.py:_zip_xml."""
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
    PY_FN = "_zip_xml"
    C_FN = "_zip_xml"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _buf = io.BytesIO()
        with zipfile.ZipFile(_buf, "w") as _zf:
            pass
        _buf.seek(0)
        _zf = zipfile.ZipFile(_buf)
        try:
            r = self._fn(_zf, fx.get("name") or "xl/sharedStrings.xml", optional=True)
            return str(getattr(r, "tag", ""))
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
