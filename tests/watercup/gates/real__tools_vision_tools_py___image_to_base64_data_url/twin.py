"""twin for tools/vision_tools.py:_image_to_base64_data_url."""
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
    PY_MODULE = "tools/vision_tools.py"
    PY_FN = "_image_to_base64_data_url"
    C_FN = "_image_to_base64_data_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        p = Path(tempfile.mkdtemp(prefix="ve-img-")) / "x.png"
        p.write_bytes(b"\x89PNG\r\n\x1a\nabc")
        return str(self._fn(p))[:40]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
