"""twin for plugins/model-providers/google/native_adapter.py:_build_gemini_contents."""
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
    PY_MODULE = "plugins/model-providers/google/native_adapter.py"
    PY_FN = "_build_gemini_contents"
    C_FN = "_build_gemini_contents"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            msgs = [{"role": "system", "content": "Be helpful"}, {"role": "user", "content": "hi"}, {"role": "assistant", "content": "hello", "tool_calls": [{"id": "call-1", "function": {"name": "lookup", "arguments": "{\"q\": \"x\"}"}}]}, {"role": "tool", "tool_call_id": "call-1", "content": "{\"temp\": 72}"}, {"role": "user", "content": "thanks"}]
            contents, system = mod._build_gemini_contents(msgs)
            return "%d:%s:%s:%s:%s" % (len(contents), contents[0]["role"], contents[1]["role"], contents[2]["parts"][0]["functionResponse"]["name"], system["parts"][0]["text"] if system else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
