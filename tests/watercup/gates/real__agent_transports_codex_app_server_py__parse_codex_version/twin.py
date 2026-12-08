"""twin for agent/transports/codex_app_server.py:parse_codex_version."""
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
    PY_FN = "parse_codex_version"
    C_FN = "parse_codex_version"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod.parse_codex_version
            a = f("codex-cli 0.130.0 (abc)")
            b = f("no version here")
            return "%s|%s" % (".".join(map(str, a)) if a else "None", ".".join(map(str, b)) if b else "None")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
