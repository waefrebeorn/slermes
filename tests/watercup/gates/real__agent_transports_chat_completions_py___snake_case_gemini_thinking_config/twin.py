"""twin for agent/transports/chat_completions.py:_snake_case_gemini_thinking_config."""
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
    PY_FN = "_snake_case_gemini_thinking_config"
    C_FN = "_snake_case_gemini_thinking_config"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._snake_case_gemini_thinking_config
            a = f({"thinkingBudget": 1024, "includeThoughts": True})
            return "%s" % (sorted(a.items()) if isinstance(a, dict) else a,)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
