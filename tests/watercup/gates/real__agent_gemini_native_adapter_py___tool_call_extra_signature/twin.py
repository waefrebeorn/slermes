"""twin for plugins/model-providers/google/native_adapter.py:_tool_call_extra_signature."""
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
    PY_FN = "_tool_call_extra_signature"
    C_FN = "_tool_call_extra_signature"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._tool_call_extra_signature
            a = f({"extra_content": {"google": {"thought_signature": "sig-1"}}})
            b = f({"extra_content": {"thought_signature": "sig-2"}})
            c = f({})
            d = f({"extra_content": {"google": {"thoughtSignature": "sig-3"}}})
            return "%s|%s|%s|%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
