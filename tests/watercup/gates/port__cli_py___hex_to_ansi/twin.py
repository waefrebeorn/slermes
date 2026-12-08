"""twin for hermes_cli/cli_render.py:_hex_to_ansi."""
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
    PY_FN = "_hex_to_ansi"
    C_FN = "_hex_to_ansi"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import cli as _climod
            mod = self._mod
            orig = _climod._maybe_remap_for_light_mode
            try:
                _climod._maybe_remap_for_light_mode = lambda c: c
                a = mod._hex_to_ansi("#FFD700").replace(chr(27), "<ESC>")
                b = mod._hex_to_ansi("#FF0000", bold=True).replace(chr(27), "<ESC>")
                c = mod._hex_to_ansi("nope").replace(chr(27), "<ESC>")
                return "%s|%s|%s" % (a, b, c)
            finally:
                _climod._maybe_remap_for_light_mode = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
