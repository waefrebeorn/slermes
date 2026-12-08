"""twin for agent/plugin_llm.py:_json_response_format."""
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
    PY_FN = "_json_response_format"
    C_FN = "_json_response_format"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._json_response_format
            a = f(json_mode=False, json_schema=None)
            b = f(json_mode=True, json_schema=None)
            c = f(json_mode=False, json_schema={"type": "object"})
            return "%s|%s|%s:%s" % (a is None, b["response_format"]["type"], c["response_format"]["type"], c["response_format"]["json_schema"]["name"])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
