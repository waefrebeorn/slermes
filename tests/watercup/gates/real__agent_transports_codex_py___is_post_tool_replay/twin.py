"""twin for agent/transports/codex.py:_is_post_tool_replay."""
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
    PY_MODULE = "agent/transports/codex.py"
    PY_FN = "_is_post_tool_replay"
    C_FN = "_is_post_tool_replay"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._is_post_tool_replay
            msgs = [{"role": "assistant", "tool_calls": [{"id": "call-1"}]}, {"role": "tool", "tool_call_id": "call-1", "content": "ok"}]
            a = f(msgs)
            b = f([{"role": "assistant", "tool_calls": [{"id": "call-1"}]}, {"role": "tool", "tool_call_id": "other", "content": "ok"}])
            c = f([{"role": "assistant", "content": "hi"}])
            e = f([{"role": "system", "content": "s"}, {"role": "assistant", "tool_calls": [{"id": "call-1"}]}, {"role": "tool", "tool_call_id": "call-1", "content": "ok"}])
            return "%s:%s:%s:%s" % (a, b, c, e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
