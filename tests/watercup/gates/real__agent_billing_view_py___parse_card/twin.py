"""twin for agent/billing_view.py:_parse_card."""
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
    PY_FN = "_parse_card"
    C_FN = "_parse_card"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._parse_card
            a = f({"brand": "Visa", "last4": "4242", "resolvedVia": "subPin"})
            b = f({"brand": "Visa"})
            c = f("not-a-dict")
            return "%s:%s:%s:%s:%s" % (a.brand if a else "-", a.last4 if a else "-", a.resolved_via if a else "-", b is None, c is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
