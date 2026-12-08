"""twin for agent/transports/chat_completions.py:_raise_gemini_thinking_max_tokens."""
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
    PY_FN = "_raise_gemini_thinking_max_tokens"
    C_FN = "_raise_gemini_thinking_max_tokens"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._raise_gemini_thinking_max_tokens
            a = f("gemini-2.5-pro", {"effort": "high"}, 100)
            b = f("gpt-5", {"effort": "high"}, 100)
            return "%s|%s" % (a, b)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
