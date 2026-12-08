"""twin for tools/bot_relay.py:turn_wait_seconds."""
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
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/bot_relay.py"
    PY_FN = "turn_wait_seconds"
    C_FN = "turn_wait_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._bot_mode_cfg = lambda key, loader=None: None
            a = mod.turn_wait_seconds()
            mod._bot_mode_cfg = lambda key, loader=None: "45"
            b = mod.turn_wait_seconds()
            mod._bot_mode_cfg = lambda key, loader=None: -3
            c = mod.turn_wait_seconds()
            err = "none"
            mod._bot_mode_cfg = lambda key, loader=None: "abc"
            try:
                mod.turn_wait_seconds()
            except Exception as exc:
                err = type(exc).__name__
            return "%s|%s|%s|%s" % (a, b, c, err)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
