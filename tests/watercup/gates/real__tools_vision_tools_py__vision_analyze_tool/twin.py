"""twin for tools/vision_tools.py:vision_analyze_tool."""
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
    PY_FN = "vision_analyze_tool"
    C_FN = "vision_analyze_tool"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        async def _boom(*a, **k):
            raise ValueError("boom-prep")
        self._mod._prepare_image = _boom
        r = asyncio.run(self._fn("", "prompt"))
        return str(r)[:70]


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
