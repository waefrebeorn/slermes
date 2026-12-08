"""twin for plugins/model-providers/google/native_adapter.py:probe_gemini_tier."""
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
    PY_FN = "probe_gemini_tier"
    C_FN = "probe_gemini_tier"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            empty = mod.probe_gemini_tier("")
            orig_httpx = mod.httpx
            seen = {}
            class _Resp:
                status_code = 200
                headers = {"x-ratelimit-limit-requests-per-day": "500"}
                text = "ok"
            class _Client:
                def __init__(self, timeout=None):
                    pass
                def __enter__(self):
                    return self
                def __exit__(self, *a):
                    return False
                def post(self, url, json=None, headers=None):
                    seen["url"] = url
                    return _Resp()
            fake = types.SimpleNamespace(Client=_Client)
            try:
                mod.httpx = fake
                tier = mod.probe_gemini_tier("probe-key", base_url="https://generativelanguage.googleapis.com/v1beta")
                return "%s:%s:%s" % (empty, tier, str(seen.get("url", "")).endswith(":generateContent"))
            finally:
                mod.httpx = orig_httpx
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
