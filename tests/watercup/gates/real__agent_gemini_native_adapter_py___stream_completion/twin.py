"""twin for plugins/model-providers/google/native_adapter.py:_stream_completion."""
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
    PY_FN = "_stream_completion"
    C_FN = "_stream_completion"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Client = vars(mod).get("GeminiNativeClient")
            obj = object.__new__(Client)
            obj.api_key = "probe-key"
            obj.base_url = "http://x"
            obj._default_headers = {}
            class _Resp:
                status_code = 200
                def iter_text(self):
                    return iter(['data: {"candidates": [{"content": {"parts": [{"text": "hi"}]}, "finishReason": "STOP"}], "usageMetadata": {"promptTokenCount": 1, "candidatesTokenCount": 1, "totalTokenCount": 2}}\n'])
            class _CM:
                def __enter__(self):
                    return _Resp()
                def __exit__(self, *a):
                    return False
            class _FakeHTTP:
                def stream(self, method, url, json=None, headers=None, timeout=None):
                    return _CM()
            obj._http = _FakeHTTP()
            chunks = list(obj._stream_completion("gemini-x", "http://x/models/gemini-x:streamGenerateContent?alt=sse", {"generationConfig": {"maxOutputTokens": 10}}, None))
            return "%d:%s:%s" % (len(chunks), chunks[0].choices[0].delta.content if chunks else "-", chunks[-1].choices[0].finish_reason if chunks else "-")
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
