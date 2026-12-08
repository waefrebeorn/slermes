"""twin for agent/pet/generate/atlas.py:_sever_expected_gutters."""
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
    PY_FN = "_sever_expected_gutters"
    C_FN = "_sever_expected_gutters"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from PIL import Image
        img = Image.new("RGBA", (4, 4), (0, 0, 0, 0))
        try:
            r = self._fn(img, fx.get("frame_count") or 1)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
