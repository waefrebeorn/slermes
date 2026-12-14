"""twin for tools/vision_tools.py:_crop_image_region."""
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
    PY_FN = "_crop_image_region"
    C_FN = "_crop_image_region"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        d = Path(tempfile.mkdtemp(prefix="ve-img-"))
        p = d / "x.png"
        try:
            from PIL import Image as _Im
            _Im.new("RGB", (10, 5), (255, 0, 0)).save(p, format="PNG")
        except Exception:
            p.write_bytes(b"\x89PNG\r\n\x1a\nabc")
        r = self._fn(p, [0, 0, 2, 2])
        out = "%s:%s:%s" % (r[1], r[2], r[0] is not None)
        if r[0] is not None:
            try:
                Path(r[0]).unlink(missing_ok=True)
            except Exception:
                pass
        return out


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
