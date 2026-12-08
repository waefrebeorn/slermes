"""twin for agent/pet/generate/atlas.py:_fit_to_cell."""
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
    PY_FN = "_fit_to_cell"
    C_FN = "_fit_to_cell"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        from PIL import Image
        img = Image.new("RGBA", (2, 2), (0, 0, 0, 0))
        try:
            r = self._fn(img, fx.get("w") or 10, fx.get("h") or 10)
            return "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
