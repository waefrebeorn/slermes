"""twin for agent/memory_provider.py:name."""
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
    PY_MODULE = "agent/memory_provider.py"
    PY_FN = "name"
    C_FN = "name"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            Base = vars(self._mod).get("MemoryProvider")
            if Base is None:
                return "noclass"
            try:
                Base()
                return "instantiated"
            except TypeError:
                return "%d:%s" % (len(Base.__abstractmethods__), "name" in Base.__abstractmethods__)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
