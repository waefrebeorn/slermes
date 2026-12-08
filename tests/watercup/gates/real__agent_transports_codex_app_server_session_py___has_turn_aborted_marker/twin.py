"""twin for agent/transports/codex_app_server_session.py:_has_turn_aborted_marker."""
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
    PY_MODULE = "agent/transports/codex_app_server_session.py"
    PY_FN = "_has_turn_aborted_marker"
    C_FN = "_has_turn_aborted_marker"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._has_turn_aborted_marker
            return "%s:%s:%s:%s" % (f("x <turn_aborted> y"), f("<turn_aborted/>"), f("normal"), f(""))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
