"""twin for plugins/model-providers/google/native_adapter.py:_translate_tool_choice_to_gemini."""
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
    PY_FN = "_translate_tool_choice_to_gemini"
    C_FN = "_translate_tool_choice_to_gemini"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._translate_tool_choice_to_gemini
            a = f("auto")
            b = f("required")
            c = f({"function": {"name": "lookup"}})
            d = f(None)
            e = f("bogus")
            return "%s|%s|%s:%s|%s|%s" % (a["functionCallingConfig"]["mode"], b["functionCallingConfig"]["mode"], c["functionCallingConfig"]["mode"], c["functionCallingConfig"]["allowedFunctionNames"][0], d, e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
