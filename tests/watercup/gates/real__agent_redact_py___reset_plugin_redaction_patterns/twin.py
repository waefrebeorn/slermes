"""twin for agent/redact.py:_reset_plugin_redaction_patterns."""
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
    PY_FN = "_reset_plugin_redaction_patterns"
    C_FN = "_reset_plugin_redaction_patterns"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            self._mod._reset_plugin_redaction_patterns()
            n0 = self._mod.register_redaction_patterns(["zzq_[A-Za-z0-9]+"], source="probe")
            self._mod._reset_plugin_redaction_patterns()
            return "%d:%d:%s" % (n0, len(self._mod._plugin_patterns()), "zzq_" in self._mod._PREFIX_SUBSTRINGS)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
