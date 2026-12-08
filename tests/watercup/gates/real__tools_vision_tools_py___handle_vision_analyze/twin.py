"""twin for tools/vision_tools.py:_handle_vision_analyze."""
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
    PY_FN = "_handle_vision_analyze"
    C_FN = "_handle_vision_analyze"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        self._mod._should_use_native_vision_fast_path = lambda: False
        async def _stub(url, prompt, model=None, task_id=None, region=None):
            return "stub-analysis"
        self._mod.vision_analyze_tool = _stub
        return str(asyncio.run(self._fn({"image_url": "x.png", "question": "q"})))


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
