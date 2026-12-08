"""twin for hermes_cli/cli_render.py:_maybe_remap_for_light_mode."""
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
    PY_FN = "_maybe_remap_for_light_mode"
    C_FN = "_maybe_remap_for_light_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import cli as _climod
            mod = self._mod
            orig = _climod._detect_light_mode
            try:
                _climod._detect_light_mode = lambda: True
                a = mod._maybe_remap_for_light_mode("#FFD700")
                b = mod._maybe_remap_for_light_mode("#ffd700")
                c = mod._maybe_remap_for_light_mode("#123456")
                d = mod._maybe_remap_for_light_mode("red")
                _climod._detect_light_mode = lambda: False
                e = mod._maybe_remap_for_light_mode("#FFD700")
                return "%s|%s|%s|%s|%s" % (a, b, c, d, e)
            finally:
                _climod._detect_light_mode = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
