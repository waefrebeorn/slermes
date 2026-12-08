"""twin for tools/vision_tools.py:_handle_video_analyze."""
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
    PY_FN = "_handle_video_analyze"
    C_FN = "_handle_video_analyze"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        r = self._fn({"video_url": "x.mp4", "question": "q"})
        t = type(r).__name__
        if asyncio.iscoroutine(r):
            r.close()
        return t


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
