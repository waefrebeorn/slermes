"""twin for plugins/model-providers/google/native_adapter.py:_make_stream_chunk."""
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
    PY_FN = "_make_stream_chunk"
    C_FN = "_make_stream_chunk"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            ch = mod._make_stream_chunk(model="gemini-x", content="hi", finish_reason="stop")
            return "%s:%s:%s" % (ch.object, ch.choices[0].delta.content, ch.choices[0].finish_reason)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
