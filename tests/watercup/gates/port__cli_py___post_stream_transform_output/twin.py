"""twin for hermes_cli/cli_render.py:_post_stream_transform_output."""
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
    PY_MODULE = "hermes_cli/cli_render.py"
    PY_FN = "_post_stream_transform_output"
    C_FN = "_post_stream_transform_output"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._post_stream_transform_output
            a = f("anything", None)
            b = f("anything", {"response_transformed": False})
            c = f("Hello world", {"response_transformed": True, "pre_transform_response": "Hello "})
            d = f("brand new", {"response_transformed": True, "pre_transform_response": "orig "})
            return "%s|%s|%s|%s" % (repr(a), repr(b), c, d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
