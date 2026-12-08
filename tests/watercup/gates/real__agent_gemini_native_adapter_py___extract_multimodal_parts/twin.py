"""twin for plugins/model-providers/google/native_adapter.py:_extract_multimodal_parts."""
import io
import json
import logging
import os
import queue
import re
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "plugins/model-providers/google/native_adapter.py"
    PY_FN = "_extract_multimodal_parts"
    C_FN = "_extract_multimodal_parts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._extract_multimodal_parts
            parts = f([{"type": "text", "text": "hi"}, {"type": "image_url", "image_url": {"url": "data:image/png;base64,aGk="}}])
            solo = f("solo")
            return "%d:%s:%s:%d" % (len(parts), parts[0].get("text"), parts[1]["inlineData"]["mimeType"], len(solo))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
