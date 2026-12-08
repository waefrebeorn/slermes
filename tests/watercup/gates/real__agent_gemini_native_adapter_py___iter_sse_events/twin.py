"""twin for plugins/model-providers/google/native_adapter.py:_iter_sse_events."""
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
    PY_FN = "_iter_sse_events"
    C_FN = "_iter_sse_events"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            class _Resp:
                def __init__(self, chunks):
                    self._chunks = chunks
                def iter_text(self):
                    return iter(self._chunks)
            r1 = _Resp(['data: {"a": 1}\n', 'data: {"b": 2}\n', 'data: [DONE]\n', 'data: {"c": 3}\n'])
            evs = list(mod._iter_sse_events(r1))
            r2 = _Resp(['data: {"x": 9}'])
            evs2 = list(mod._iter_sse_events(r2))
            return "%d:%s:%d:%s" % (len(evs), evs[0].get("a") if evs else "-", len(evs2), evs2[0].get("x") if evs2 else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
