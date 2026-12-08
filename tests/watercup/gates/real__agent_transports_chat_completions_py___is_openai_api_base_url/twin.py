"""twin for agent/transports/chat_completions.py:_is_openai_api_base_url."""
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
    PY_FN = "_is_openai_api_base_url"
    C_FN = "_is_openai_api_base_url"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._is_openai_api_base_url
            return "%s:%s:%s:%s" % (f("https://api.openai.com/v1"), f("https://api.openai.com.evil.com/v1"), f(None), f("https://us.api.openai.com/v1"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
