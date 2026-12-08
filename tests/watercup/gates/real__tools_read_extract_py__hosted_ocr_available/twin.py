"""twin for tools/read_extract.py:hosted_ocr_available."""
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
    PY_FN = "hosted_ocr_available"
    C_FN = "hosted_ocr_available"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_hosted_ocr_config", None)
        try:
            if saved is not None:
                mod._hosted_ocr_config = lambda: (False, None, "")
            r = self._fn()
            return str(r)
        finally:
            if saved is not None:
                mod._hosted_ocr_config = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
