"""twin for hermes_cli/cli_render.py:_render_final_assistant_content."""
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
    PY_FN = "_render_final_assistant_content"
    C_FN = "_render_final_assistant_content"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import cli as _climod
            mod = self._mod
            orig = _climod._terminal_columns
            try:
                _climod._terminal_columns = lambda: 80
                raw = mod._render_final_assistant_content("hi **bold**", mode="raw")
                strip = mod._render_final_assistant_content("hi **bold**", mode="strip")
                rend = mod._render_final_assistant_content("hi **bold**", mode="render")
                return "%s|%s|%s" % (raw.plain, strip.plain, type(rend).__name__)
            finally:
                _climod._terminal_columns = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
