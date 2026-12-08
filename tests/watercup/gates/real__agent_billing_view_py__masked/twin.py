"""twin for agent/billing_view.py:masked."""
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
    PY_FN = "masked"
    C_FN = "masked"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Card = vars(mod).get("CardInfo")
            a = Card(brand="Visa", last4="4242").masked
            b = Card(brand="Link", last4="").masked
            return "%s:%d:%s" % (a.startswith("Visa"), len(a), b == "Link")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
