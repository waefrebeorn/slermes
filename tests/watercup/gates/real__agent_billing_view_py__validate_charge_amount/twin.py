"""twin for agent/billing_view.py:validate_charge_amount."""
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
    PY_FN = "validate_charge_amount"
    C_FN = "validate_charge_amount"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            from decimal import Decimal as _Dec
            f = self._mod.validate_charge_amount
            lo, hi = _Dec(5), _Dec(500)
            a = f("$25", min_usd=lo, max_usd=hi)
            b = f("0", min_usd=lo, max_usd=hi)
            c = f("10.005", min_usd=lo, max_usd=hi)
            d = f("3", min_usd=lo, max_usd=hi)
            e = f("600", min_usd=lo, max_usd=hi)
            g = f("", min_usd=lo, max_usd=hi)
            return "%s:%s:%s:%s:%s:%s" % (a.ok, "greater than $0" in (b.error or ""), "smaller than a cent" in (c.error or ""), "Minimum is $5" in (d.error or ""), "Maximum is $500" in (e.error or ""), "dollar amount" in (g.error or ""))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
