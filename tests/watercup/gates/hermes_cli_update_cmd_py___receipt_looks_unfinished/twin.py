"""twin for hermes_cli/update_cmd_fleet.py:_receipt_looks_unfinished."""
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
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_receipt_looks_unfinished"
    C_FN = "_receipt_looks_unfinished"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._receipt_looks_unfinished
            return "%s:%s:%s:%s:%s:%s" % (f({"exit_code": 0, "outcome": "success"}), f({"exit_code": 1}), f({"outcome": "failed"}), f({"gateway_restart": {"incomplete": True}}), f({"outcome": "refused", "stop_reason": "x"}), f({"outcome": "refused"}))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
