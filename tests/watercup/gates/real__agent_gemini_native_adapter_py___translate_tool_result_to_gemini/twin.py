"""twin for plugins/model-providers/google/native_adapter.py:_translate_tool_result_to_gemini."""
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
    PY_FN = "_translate_tool_result_to_gemini"
    C_FN = "_translate_tool_result_to_gemini"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._translate_tool_result_to_gemini
            a = f({"tool_call_id": "call-1", "name": "lookup", "content": "{\"temp\": 72}"}, {"call-1": "lookup"})
            b = f({"tool_call_id": "c2", "content": "sunny"}, {})
            c = f({"tool_call_id": "c3", "content": "{\"\$ref\": \"#/\$defs/X\"}"}, {})
            fr_c = c["functionResponse"]["response"]
            return "%s:%s:%s:%s:%s" % (a["functionResponse"]["name"], a["functionResponse"]["response"].get("temp"), b["functionResponse"]["response"].get("output"), fr_c.get("output", "").startswith("{"), "$ref" in fr_c.get("output", ""))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
