"""twin for agent/transports/chat_completions.py:_add_prompt_cache_key."""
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
    PY_FN = "_add_prompt_cache_key"
    C_FN = "_add_prompt_cache_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._add_prompt_cache_key
            msgs = [{"role": "system", "content": "Be helpful"}, {"role": "user", "content": "hi"}]
            kw = {}
            f(kw, messages=msgs, tools=[{"name": "lookup"}], supports_prompt_cache_key=True, session_id="sess-1")
            kw2 = {}
            f(kw2, messages=msgs, tools=None, supports_prompt_cache_key=False, session_id="sess-1")
            kw3 = {"prompt_cache_key": "k" * 100}
            f(kw3, messages=msgs, tools=None, supports_prompt_cache_key=True, session_id="sess-1")
            return "%s:%d:%s:%d" % (kw.get("prompt_cache_key", "").startswith("pck_"), len(kw.get("prompt_cache_key", "")), "prompt_cache_key" not in kw2, len(kw3.get("prompt_cache_key", "")))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
