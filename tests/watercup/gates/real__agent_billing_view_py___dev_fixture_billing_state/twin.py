"""twin for agent/billing_view.py:_dev_fixture_billing_state."""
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
    PY_FN = "_dev_fixture_billing_state"
    C_FN = "_dev_fixture_billing_state"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved_env = os.environ.get("HERMES_DEV_BILLING_FIXTURE")
            try:
                os.environ["HERMES_DEV_BILLING_FIXTURE"] = "card"
                a = mod._dev_fixture_billing_state()
                os.environ["HERMES_DEV_BILLING_FIXTURE"] = "logged-out"
                b = mod._dev_fixture_billing_state()
                os.environ["HERMES_DEV_BILLING_FIXTURE"] = "bogus"
                c = mod._dev_fixture_billing_state()
                os.environ.pop("HERMES_DEV_BILLING_FIXTURE", None)
                d = mod._dev_fixture_billing_state()
                return "%s:%s:%s:%s:%s" % (a.logged_in if a else "-", a.card.brand if a and a.card else "-", b.logged_in if b else "-", "unknown HERMES_DEV_BILLING_FIXTURE" in (c.error or "") if c else False, d is None)
            finally:
                if saved_env is None:
                    os.environ.pop("HERMES_DEV_BILLING_FIXTURE", None)
                else:
                    os.environ["HERMES_DEV_BILLING_FIXTURE"] = saved_env
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
