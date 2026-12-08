"""twin for tools/read_extract.py:_anydoc."""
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
    PY_FN = "_anydoc"
    C_FN = "_anydoc"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_anydoc_module", None)
        try:
            mod._anydoc_module = None
            return "None" if self._fn() is None else "value"
        finally:
            mod._anydoc_module = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
