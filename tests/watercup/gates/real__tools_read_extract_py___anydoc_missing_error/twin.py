"""twin for tools/read_extract.py:_anydoc_missing_error."""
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
    PY_FN = "_anydoc_missing_error"
    C_FN = "_anydoc_missing_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("path") or "x.doc"))[:60]

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
