"""twin for agent/transports/chat_completions.py:convert_messages."""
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
    PY_FN = "convert_messages"
    C_FN = "convert_messages"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Transport = vars(mod).get("ChatCompletionsTransport")
            obj = object.__new__(Transport)
            msgs = [{"role": "system", "content": "Be helpful", "timestamp": 123}, {"role": "assistant", "content": "hi", "tool_calls": [], "reasoning_content": "secret"}, {"role": "user", "content": "q"}]
            out = obj.convert_messages(msgs, model="gpt-5", base_url="https://api.openai.com/v1", provider="openai")
            return "%s:%s:%s" % ("timestamp" not in out[0], "tool_calls" not in out[1], out[2] is msgs[2])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
