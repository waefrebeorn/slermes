"""twin for plugins/model-providers/google/native_adapter.py:_translate_tool_call_to_gemini."""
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
    PY_FN = "_translate_tool_call_to_gemini"
    C_FN = "_translate_tool_call_to_gemini"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._translate_tool_call_to_gemini
            tc = {"id": "call-1", "function": {"name": "lookup", "arguments": "{\"q\": \"x\"}"}}
            a = f(tc)
            b = f({"function": {"name": "lookup", "arguments": "{bad"}, "extra_content": {"google": {"thought_signature": "sig-9"}}})
            return "%s:%s:%s:%s:%s" % (a["functionCall"]["name"], a["functionCall"]["args"].get("q"), a["thoughtSignature"], "id" in a["functionCall"], b["thoughtSignature"])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
