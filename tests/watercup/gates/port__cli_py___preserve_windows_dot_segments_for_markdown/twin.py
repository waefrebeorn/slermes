"""twin for hermes_cli/cli_render.py:_preserve_windows_dot_segments_for_markdown."""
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
    PY_FN = "_preserve_windows_dot_segments_for_markdown"
    C_FN = "_preserve_windows_dot_segments_for_markdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._preserve_windows_dot_segments_for_markdown
            bs = chr(92)
            p = "C:" + bs + "Users" + bs + "me" + bs + ".hidden" + bs + "file.txt"
            a = f(p)
            b = f("plain text")
            return "%s|%s" % (a, b)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
