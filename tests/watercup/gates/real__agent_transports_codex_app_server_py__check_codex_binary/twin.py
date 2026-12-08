"""twin for agent/transports/codex_app_server.py:check_codex_binary."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/transports/codex_app_server.py"
    PY_FN = "check_codex_binary"
    C_FN = "check_codex_binary"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            ok, msg = self._mod.check_codex_binary("definitely-missing-codex-bin-xyz")
            return "%s:%s" % (ok, msg)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
