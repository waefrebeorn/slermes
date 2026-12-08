"""twin for agent/billing_view.py:can_change_plan."""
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
    PY_FN = "can_change_plan"
    C_FN = "can_change_plan"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            BS = vars(mod).get("BillingState")
            a = BS(logged_in=True, role="MEMBER", can_change_plan_raw=True).can_change_plan
            b = BS(logged_in=True, role="ADMIN", can_change_plan_raw=None).can_change_plan
            c = BS(logged_in=True, role="MEMBER", can_change_plan_raw=None).can_change_plan
            return "%s:%s:%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
