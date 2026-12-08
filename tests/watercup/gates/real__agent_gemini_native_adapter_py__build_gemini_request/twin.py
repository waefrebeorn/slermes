"""twin for plugins/model-providers/google/native_adapter.py:build_gemini_request."""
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
    PY_FN = "build_gemini_request"
    C_FN = "build_gemini_request"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            msgs = [{"role": "user", "content": "hi"}]
            r1 = mod.build_gemini_request(messages=msgs, temperature=0.5, max_tokens=100, model="gemini-2.5-flash")
            g1 = r1["generationConfig"]
            r2 = mod.build_gemini_request(messages=msgs, tool_choice="required", response_format={"type": "json_object"}, model="gemini-2.5-flash")
            g2 = r2["generationConfig"]
            return "%s:%s:%d:%s:%s" % (g1.get("temperature"), g1.get("maxOutputTokens"), len(r1["contents"]), r1["contents"][0]["role"], "responseMimeType" in g2)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
