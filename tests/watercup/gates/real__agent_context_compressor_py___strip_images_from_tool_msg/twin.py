"""twin for agent/context_compressor.py:_strip_images_from_tool_msg."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_strip_images_from_tool_msg"
    C_FN = "_strip_images_from_tool_msg"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        msg = {"role": "tool", "content": fx.get("content")}
        r = self._fn(msg)
        return "None" if r is None else "newmsg"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
