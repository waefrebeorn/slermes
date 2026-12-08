"""twin for agent/plugin_llm.py:_normalize_input_block."""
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
    PY_MODULE = "agent/plugin_llm.py"
    PY_FN = "_normalize_input_block"
    C_FN = "_normalize_input_block"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            f = mod._normalize_input_block
            TextCls = vars(mod).get("PluginLlmTextInput")
            ImgCls = vars(mod).get("PluginLlmImageInput")
            a = f(TextCls("hi"))
            b = f(ImgCls(data=b"hi"))
            c = f({"type": "text", "text": "yo"})
            err = "none"
            try:
                f(123)
            except ValueError as exc:
                err = type(exc).__name__
            return "%s:%s:%d:%s:%s" % (a["text"], b["mime_type"], len(b["data"]), c["text"], err)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
