"""twin for agent/billing_view.py:_parse_monthly_cap."""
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
    PY_FN = "_parse_monthly_cap"
    C_FN = "_parse_monthly_cap"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._parse_monthly_cap
            a = f({"limitUsd": "100", "spentThisMonthUsd": "12.5", "isDefaultCeiling": True})
            b = f("nope")
            return "%s:%s:%s:%s" % (a.limit_usd if a else "-", a.spent_this_month_usd if a else "-", a.is_default_ceiling if a else "-", b is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
