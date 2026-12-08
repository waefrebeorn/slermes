"""twin for plugins/model-providers/google/native_adapter.py:gemini_http_error."""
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
    PY_FN = "gemini_http_error"
    C_FN = "gemini_http_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import httpx
            mod = self._mod
            body = {"error": {"status": "RESOURCE_EXHAUSTED", "message": "free_tier quota exceeded", "details": [{"@type": "type.googleapis.com/google.rpc.ErrorInfo", "reason": "RATE_LIMIT_EXCEEDED", "metadata": {"q": "1"}}]}}
            resp = httpx.Response(429, json=body, headers={"Retry-After": "7"})
            err = mod.gemini_http_error(resp, api_key="AIzaX")
            return "%s:%d:%s:%s:%s" % (err.code, err.status_code, err.retry_after, "free tier" in str(err).lower(), err.details.get("reason"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
