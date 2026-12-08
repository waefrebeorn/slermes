"""twin for hermes_cli/update_cmd_fleet.py:_restart_phase_failure_is_incomplete."""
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
    PY_FN = "_restart_phase_failure_is_incomplete"
    C_FN = "_restart_phase_failure_is_incomplete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._restart_phase_failure_is_incomplete
            return "%s:%s:%s:%s:%s" % (f(None, None), f(None, []), f([], []), f([], [123]), f([123], []))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
