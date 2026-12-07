"""twin for agent/context_compressor.py:_is_image_part."""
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
    PY_FN = "_is_image_part"
    C_FN = "_is_image_part"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        part = {"type": fx.get("type")} if fx.get("is_dict") else fx.get("type")
        return str(self._fn(part))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
