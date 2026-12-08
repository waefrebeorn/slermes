"""twin for agent/transports/chat_completions.py:_is_gemini_openai_compat_base_url."""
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
    PY_FN = "_is_gemini_openai_compat_base_url"
    C_FN = "_is_gemini_openai_compat_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._is_gemini_openai_compat_base_url
            a = f("https://generativelanguage.googleapis.com/v1beta/openai/")
            b = f("https://api.openai.com/v1")
            c = f(None)
            return "%s:%s:%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
