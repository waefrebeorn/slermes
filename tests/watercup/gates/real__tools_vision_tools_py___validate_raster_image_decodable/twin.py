"""twin for tools/vision_tools.py:_validate_raster_image_decodable."""
import asyncio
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
    PY_MODULE = "tools/vision_tools_image_prep.py"
    PY_FN = "_validate_raster_image_decodable"
    C_FN = "_validate_raster_image_decodable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        d = Path(tempfile.mkdtemp(prefix="ve-img-"))
        p = d / "x.png"
        try:
            from PIL import Image as _Im
            _Im.new("RGB", (10, 5), (255, 0, 0)).save(p, format="PNG")
        except Exception:
            p.write_bytes(b"\x89PNG\r\n\x1a\nabc")
        return str(self._fn(p))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
