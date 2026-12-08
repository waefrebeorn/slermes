"""twin for agent/transports/chat_completions.py:_static_prompt_instructions."""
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
    PY_MODULE = "agent/transports/chat_completions.py"
    PY_FN = "_static_prompt_instructions"
    C_FN = "_static_prompt_instructions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._static_prompt_instructions
            a = f([{"role": "system", "content": "Be helpful"}, {"role": "user", "content": "hi"}])
            b = f([{"role": "user", "content": "hi"}])
            c = f([])
            d = f([{"role": "developer", "content": [{"type": "text", "text": "a"}]}])
            return "%s|%s|%s|%s" % (a, repr(b), repr(c), d)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
