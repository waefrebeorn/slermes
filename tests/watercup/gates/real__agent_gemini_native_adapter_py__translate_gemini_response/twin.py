"""twin for plugins/model-providers/google/native_adapter.py:translate_gemini_response."""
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
    PY_FN = "translate_gemini_response"
    C_FN = "translate_gemini_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            r1 = mod.translate_gemini_response({"candidates": [{"content": {"parts": [{"text": "hello "}, {"text": "world"}]}, "finishReason": "STOP"}], "usageMetadata": {"promptTokenCount": 3, "candidatesTokenCount": 2, "totalTokenCount": 5}}, "gemini-x")
            m1 = r1.choices[0].message
            r2 = mod.translate_gemini_response({"candidates": [{"content": {"parts": [{"functionCall": {"name": "lookup", "args": {"q": "x"}, "id": "call-9"}}]}, "finishReason": "STOP"}], "usageMetadata": {}}, "gemini-x")
            c2 = r2.choices[0]
            return "%s:%s:%d:%d:%s:%s:%s" % (m1.content, r1.choices[0].finish_reason, r1.usage.prompt_tokens, r1.usage.completion_tokens, c2.finish_reason, c2.message.tool_calls[0].function.name, c2.message.tool_calls[0].id)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
