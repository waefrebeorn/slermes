"""twin for agent/transports/chat_completions.py:extract_cache_stats."""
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
import time
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/transports/chat_completions.py"
    PY_FN = "extract_cache_stats"
    C_FN = "extract_cache_stats"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Transport = vars(mod).get("ChatCompletionsTransport")
            obj = object.__new__(Transport)
            r1 = types.SimpleNamespace(usage=types.SimpleNamespace(prompt_tokens_details=types.SimpleNamespace(cached_tokens=10, cache_write_tokens=4)))
            r2 = types.SimpleNamespace(usage=types.SimpleNamespace(prompt_cache_hit_tokens=7))
            r3 = types.SimpleNamespace(usage=None)
            a = obj.extract_cache_stats(r1)
            b = obj.extract_cache_stats(r2)
            c = obj.extract_cache_stats(r3)
            return "%s|%s|%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
