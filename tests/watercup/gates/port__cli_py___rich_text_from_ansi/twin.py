"""twin for hermes_cli/cli_render.py:_rich_text_from_ansi."""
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
    PY_FN = "_rich_text_from_ansi"
    C_FN = "_rich_text_from_ansi"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            esc = chr(27)
            a = mod._rich_text_from_ansi(esc + "[31mred" + esc + "[0m plain")
            b = mod._rich_text_from_ansi("[not markup] text")
            return "%s|%s" % (a.plain, b.plain)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
