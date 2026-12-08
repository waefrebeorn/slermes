"""twin for agent/plugin_llm.py:_extract_text."""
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
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_extract_text"
    C_FN = "_extract_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._extract_text
            def _resp(content):
                return types.SimpleNamespace(choices=[types.SimpleNamespace(message=types.SimpleNamespace(content=content))])
            a = f(_resp("hello"))
            b = f(_resp([{"type": "text", "text": "a"}, {"type": "image"}, {"type": "text", "text": "b"}]))
            c = f(types.SimpleNamespace(choices=[]))
            return "%s|%s|%s" % (a, b, repr(c))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
