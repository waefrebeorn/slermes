"""twin for agent/plugin_llm.py:_extract_usage."""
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
    PY_FN = "_extract_usage"
    C_FN = "_extract_usage"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._extract_usage
            a = f(types.SimpleNamespace(usage={"prompt_tokens": 10, "completion_tokens": 5, "total_tokens": 15, "cache_read_input_tokens": 3}))
            b = f(types.SimpleNamespace(usage=None))
            c = f(types.SimpleNamespace(usage=types.SimpleNamespace(input_tokens=7, output_tokens=2)))
            return "%d:%d:%d:%d|%d:%d" % (a.input_tokens, a.output_tokens, a.total_tokens, a.cache_read_tokens, b.total_tokens, c.total_tokens)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
