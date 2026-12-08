"""twin for tools/read_extract.py:_cell_value."""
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
    PY_FN = "_cell_value"
    C_FN = "_cell_value"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cell = ET.fromstring("<c><v>hi</v></c>")
        try:
            r = self._fn(cell, [], "")
            return str(r)[:40]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
