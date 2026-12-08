"""twin for plugins/model-providers/google/native_adapter.py:is_standard_key_auth_error."""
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
    PY_FN = "is_standard_key_auth_error"
    C_FN = "is_standard_key_auth_error"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod.is_standard_key_auth_error
            a = f(401, "expected OAuth 2 access token", "ACCESS_TOKEN_TYPE_UNSUPPORTED")
            b = f(400, "API key not valid", "API_KEY_INVALID", api_key="AIza123")
            c = f(400, "API key not valid", "API_KEY_INVALID", api_key="AQ.123")
            d = f(403, "denied", "PERMISSION_DENIED")
            return "%s:%s:%s:%s" % (a, b, c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
