"""twin for gateway/platforms/api_server.py:_normalize_multimodal_content."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_normalize_multimodal_content"
    C_FN = "*aps_normalize_multimodal_content"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        content = json.loads(fx.get("content_json") or "null")
        try:
            r = self._fn(content)
            return json.dumps(r)
        except ValueError as exc:
            return "raise:" + str(exc)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
