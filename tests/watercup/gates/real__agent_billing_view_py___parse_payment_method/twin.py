"""twin for agent/billing_view.py:_parse_payment_method."""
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
    PY_FN = "_parse_payment_method"
    C_FN = "_parse_payment_method"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._parse_payment_method
            a = f({"kind": "card", "brand": "Visa", "last4": "4242"})
            b = f({"kind": "link", "email": "a@b.c"})
            c = f({"kind": "paypal"})
            d = f({})
            return "%s:%s:%s:%s:%s" % (a.kind if a else "-", a.brand if a else "-", b.email if b else "-", c.raw_kind if c else "-", d is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
