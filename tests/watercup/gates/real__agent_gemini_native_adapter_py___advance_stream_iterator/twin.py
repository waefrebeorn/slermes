"""twin for plugins/model-providers/google/native_adapter.py:_advance_stream_iterator."""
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
    PY_FN = "_advance_stream_iterator"
    C_FN = "_advance_stream_iterator"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Client = vars(mod).get("GeminiNativeClient")
            it = iter(["x"])
            a = Client._advance_stream_iterator(it)
            b = Client._advance_stream_iterator(it)
            return "%s:%s:%s" % (a[0], a[1], b[0])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
