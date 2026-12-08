"""twin for agent/plugin_llm.py:_coerce_allowlist."""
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
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_coerce_allowlist"
    C_FN = "_coerce_allowlist"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._coerce_allowlist
            def _fmt(r):
                return "%s:%s" % (sorted(r[0]) if r[0] is not None else None, r[1])
            return "%s|%s|%s" % (_fmt(f(None)), _fmt(f(["OpenAI", "*"])), _fmt(f(["A", "b"])))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
