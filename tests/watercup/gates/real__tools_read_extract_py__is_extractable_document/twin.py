"""twin for tools/read_extract.py:is_extractable_document."""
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
    PY_FN = "is_extractable_document"
    C_FN = "is_extractable_document"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("path") or "x.txt"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
