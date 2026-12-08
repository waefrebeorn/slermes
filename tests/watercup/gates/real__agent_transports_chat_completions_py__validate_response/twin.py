"""twin for agent/transports/chat_completions.py:validate_response."""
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
    PY_FN = "validate_response"
    C_FN = "validate_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Transport = vars(mod).get("ChatCompletionsTransport")
            obj = object.__new__(Transport)
            shim = types.SimpleNamespace(choices=[types.SimpleNamespace(message=types.SimpleNamespace(content="Connect timeout, please try again later.", tool_calls=None))], usage=types.SimpleNamespace(completion_tokens=0))
            normal = types.SimpleNamespace(choices=[types.SimpleNamespace(message=types.SimpleNamespace(content="hi", tool_calls=None))], usage=types.SimpleNamespace(completion_tokens=5))
            return "%s:%s:%s:%s" % (obj.validate_response(None), obj.validate_response(types.SimpleNamespace(choices=[])), obj.validate_response(shim), obj.validate_response(normal))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
