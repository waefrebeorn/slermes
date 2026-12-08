"""twin for agent/billing_view.py:format_money."""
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
    PY_FN = "format_money"
    C_FN = "format_money"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            from decimal import Decimal as _Dec
            f = self._mod.format_money
            a = f(_Dec("1000"))
            b = f(_Dec("1000"), grouped=True)
            c = f(_Dec("142.5"))
            d = f(None)
            return "%s|%s|%s|%d" % (a, b, c, len(d))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
