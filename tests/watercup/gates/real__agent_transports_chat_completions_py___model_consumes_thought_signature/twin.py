"""twin for agent/transports/chat_completions.py:_model_consumes_thought_signature."""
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
    PY_FN = "_model_consumes_thought_signature"
    C_FN = "_model_consumes_thought_signature"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._model_consumes_thought_signature
            a = f("gemini-2.5-flash")
            b = f("gpt-5", "https://generativelanguage.googleapis.com")
            c = f("gpt-5", provider="gemini")
            d = f("gpt-5")
            return "%s:%s:%s:%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
