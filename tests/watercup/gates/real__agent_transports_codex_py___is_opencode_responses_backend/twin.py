"""twin for agent/transports/codex.py:_is_opencode_responses_backend."""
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
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_is_opencode_responses_backend"
    C_FN = "_is_opencode_responses_backend"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._is_opencode_responses_backend
            a = f({"provider": "opencode-zen"})
            b = f({"base_url": "https://opencode.ai/v1"})
            c = f({"provider": "openai", "base_url": "https://api.openai.com/v1"})
            return "%s:%s:%s" % (a, b, c)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
