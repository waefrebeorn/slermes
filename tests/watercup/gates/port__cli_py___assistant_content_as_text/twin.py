"""twin for hermes_cli/cli_render.py:_assistant_content_as_text."""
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
    PY_MODULE = "hermes_cli/cli_render.py"
    PY_FN = "_assistant_content_as_text"
    C_FN = "_assistant_content_as_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._assistant_content_as_text
            a = f(None)
            b = f("hi")
            c = f([{"type": "text", "text": "a"}, {"type": "image"}, {"type": "text", "text": "b"}])
            d = f(123)
            return "%s|%s|%s|%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
