"""twin for plugins/model-providers/google/native_adapter.py:_looks_like_json_schema."""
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
    PY_FN = "_looks_like_json_schema"
    C_FN = "_looks_like_json_schema"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._looks_like_json_schema
            return "%s:%s:%s:%s" % (f({"$ref": "#/$defs/X"}), f({"a": {"b": 1}}), f([{"$ref": "#/defs"}]), f("str"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
