"""twin for agent/pet/generate/atlas.py:_frame_x_ranges."""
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
    PY_FN = "_frame_x_ranges"
    C_FN = "_frame_x_ranges"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from PIL import Image
        img = Image.new("RGBA", (2, 2), (0, 0, 0, 0))
        try:
            r = self._fn(img, fx.get("frame_count") or 2)
            return "None" if r is None else "count:%d" % len(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
