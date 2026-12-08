"""twin for agent/monitoring/gateway_health_export.py:_read_background_delegations_count."""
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
    PY_MODULE = "agent/monitoring/gateway_health_export.py"
    PY_FN = "_read_background_delegations_count"
    C_FN = "_read_background_delegations_count"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            return "%d" % self._mod._read_background_delegations_count()
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
