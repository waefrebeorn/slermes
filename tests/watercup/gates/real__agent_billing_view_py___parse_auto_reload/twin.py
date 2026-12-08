"""twin for agent/billing_view.py:_parse_auto_reload."""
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
    PY_MODULE = "agent/billing_view.py"
    PY_FN = "_parse_auto_reload"
    C_FN = "_parse_auto_reload"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._parse_auto_reload
            a = f({"enabled": True, "thresholdUsd": "5", "reloadToUsd": "25", "card": {"kind": "none"}})
            b = f({})
            return "%s:%s:%s:%s" % (a.enabled, a.threshold_usd, a.card.kind if a.card else "-", b.enabled)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
