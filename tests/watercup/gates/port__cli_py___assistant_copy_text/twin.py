"""twin for hermes_cli/cli_render.py:_assistant_copy_text."""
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
    PY_FN = "_assistant_copy_text"
    C_FN = "_assistant_copy_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            # Strengthened: the generated twin passed one fixed
            # content for every input. Pass the fixture content
            # (content_hex for byte-exact strings).
            f = self._mod._assistant_copy_text
            if "content_hex" in fx:
                return f(bytes.fromhex(str(fx.get("content_hex"))).decode("utf-8"))
            return f(fx.get("content"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
