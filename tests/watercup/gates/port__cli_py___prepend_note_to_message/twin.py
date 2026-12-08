"""twin for hermes_cli/cli_render.py:_prepend_note_to_message."""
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
    PY_FN = "_prepend_note_to_message"
    C_FN = "_prepend_note_to_message"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._prepend_note_to_message
            a = f("msg body", "note")
            b = f("msg body", "  ")
            c = f([{"type": "text", "text": "hi"}, {"type": "image"}], "note")
            d = f([{"type": "image"}], "note")
            e = f(5, "note")
            return "%s|%s|%s|%s:%s|%s" % (a.replace(chr(10), "/"), b, c[0]["text"].replace(chr(10), "/"), d[0]["text"], d[1]["type"], e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
