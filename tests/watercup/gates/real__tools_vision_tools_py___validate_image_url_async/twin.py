"""twin for tools/vision_tools.py:_validate_image_url_async."""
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
    PY_MODULE = "tools/vision_tools.py"
    PY_FN = "_validate_image_url_async"
    C_FN = "_validate_image_url_async"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(asyncio.run(self._fn(fx.get("url") or "ftp://x/y.png")))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
