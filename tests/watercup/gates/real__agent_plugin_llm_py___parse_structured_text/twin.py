"""twin for agent/plugin_llm.py:_parse_structured_text."""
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
    PY_FN = "_parse_structured_text"
    C_FN = "_parse_structured_text"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._parse_structured_text
            a_p, a_t = f(text="```json\n{\"a\": 1}\n```", json_mode=True, json_schema=None)
            b_p, b_t = f(text="not json at all", json_mode=True, json_schema=None)
            return "%s:%s|%s:%s" % (a_p.get("a") if isinstance(a_p, dict) else a_p, a_t, b_p, b_t)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
