"""twin for tools/computer_use/cua_backend.py:_computer_use_max_image_dimension."""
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
    PY_MODULE = "tools/computer_use/cua_backend.py"
    PY_FN = "_computer_use_max_image_dimension"
    C_FN = "_computer_use_max_image_dimension"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._computer_use_cfg = lambda: {}
            a = mod._computer_use_max_image_dimension()
            mod._computer_use_cfg = lambda: {"max_image_dimension": 800}
            b = mod._computer_use_max_image_dimension()
            mod._computer_use_cfg = lambda: {"max_image_dimension": 0}
            c = mod._computer_use_max_image_dimension()
            mod._computer_use_cfg = lambda: {"max_image_dimension": -5}
            d = mod._computer_use_max_image_dimension()
            mod._computer_use_cfg = lambda: {"max_image_dimension": "abc"}
            e = mod._computer_use_max_image_dimension()
            return "%s|%s|%s|%s|%s" % (a, b, c, d, e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
