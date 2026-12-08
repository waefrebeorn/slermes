"""twin for agent/transports/codex.py:validate_response."""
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
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "validate_response"
    C_FN = "validate_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod
            Transport = vars(f).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            a = obj.validate_response(None)
            b = obj.validate_response(types.SimpleNamespace(output=[object()], status="completed"))
            c = obj.validate_response(types.SimpleNamespace(output=[], status="incomplete", incomplete_details={"reason": "content_filter"}))
            d = obj.validate_response(types.SimpleNamespace(output=[], status="completed"))
            return "%s:%s:%s:%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
