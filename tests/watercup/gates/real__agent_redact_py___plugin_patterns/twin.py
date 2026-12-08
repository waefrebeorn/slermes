"""twin for agent/redact.py:_plugin_patterns."""
import json
import logging
import os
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
    PY_MODULE = "agent/redact.py"
    PY_FN = "_plugin_patterns"
    C_FN = "_plugin_patterns"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            self._mod._reset_plugin_redaction_patterns()
            v = self._mod._plugin_patterns()
            return "%s:%d" % (type(v).__name__, len(v))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
