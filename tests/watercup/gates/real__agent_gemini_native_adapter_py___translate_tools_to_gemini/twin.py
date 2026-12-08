"""twin for plugins/model-providers/google/native_adapter.py:_translate_tools_to_gemini."""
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
    PY_FN = "_translate_tools_to_gemini"
    C_FN = "_translate_tools_to_gemini"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._translate_tools_to_gemini
            tools = [{"type": "function", "function": {"name": "lookup", "description": "Look up", "parameters": {"type": "object", "properties": {"q": {"type": "string"}}}}}]
            a = f(tools)
            decl = a[0]["functionDeclarations"][0] if a else {}
            b = f([{"function": {}}])
            return "%d:%s:%s:%d" % (len(a), decl.get("name"), "parameters" in decl, len(b))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
