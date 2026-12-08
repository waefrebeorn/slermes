"""twin for agent/pet/generate/atlas.py:_significant_subject_boxes."""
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
    PY_MODULE = "agent/pet/generate/atlas.py"
    PY_FN = "_significant_subject_boxes"
    C_FN = "_significant_subject_boxes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from PIL import Image
        img = Image.new("RGBA", (4, 4), (0, 0, 0, 0))
        try:
            r = self._fn(img)
            return "count:%d" % len(r) if isinstance(r, list) else str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
