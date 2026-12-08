"""twin for tools/bot_relay.py:_envelope_ttl_seconds."""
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
    PY_FN = "_envelope_ttl_seconds"
    C_FN = "_envelope_ttl_seconds"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            mod._bot_mode_cfg = lambda key, loader=None: None
            a = mod._envelope_ttl_seconds()
            mod._bot_mode_cfg = lambda key, loader=None: "30"
            b = mod._envelope_ttl_seconds()
            mod._bot_mode_cfg = lambda key, loader=None: "abc"
            c = mod._envelope_ttl_seconds()
            mod._bot_mode_cfg = lambda key, loader=None: 0
            d = mod._envelope_ttl_seconds()
            return "%s|%s|%s|%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
