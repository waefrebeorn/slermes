"""twin for hermes_cli/cli_render.py:_strip_reasoning_tags."""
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
    PY_FN = "_strip_reasoning_tags"
    C_FN = "_strip_reasoning_tags"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._strip_reasoning_tags
            a = f("hello <think>secret thoughts</think>world <tool_call>{\"x\":1}</tool_call>done")
            b = f("keep <think>unfinished rest")
            return "%s|%s" % (a, b)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
