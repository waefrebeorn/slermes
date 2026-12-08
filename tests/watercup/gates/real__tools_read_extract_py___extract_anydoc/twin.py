"""twin for tools/read_extract.py:_extract_anydoc."""
import json
import os
import sys
import tempfile
import threading
import types
import xml.etree.ElementTree as ET
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/read_extract.py"
    PY_FN = "_extract_anydoc"
    C_FN = "_extract_anydoc"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_anydoc", None)
        try:
            if saved is not None:
                mod._anydoc = lambda: None
            try:
                r = self._fn(fx.get("path") or "x.doc")
                return str(r)[:40]
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._anydoc = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
