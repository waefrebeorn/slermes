"""twin for agent/redact.py:_rebuild_prefix_matcher."""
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
    PY_FN = "_rebuild_prefix_matcher"
    C_FN = "_rebuild_prefix_matcher"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            n = len(self._mod._PREFIX_SUBSTRINGS)
            self._mod._rebuild_prefix_matcher()
            return "%s:%s" % (self._mod._PREFIX_RE is not None, len(self._mod._PREFIX_SUBSTRINGS) == n)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
