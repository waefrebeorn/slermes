"""twin for agent/transports/chat_completions.py:build_kwargs."""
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
    PY_FN = "build_kwargs"
    C_FN = "build_kwargs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Transport = vars(mod).get("ChatCompletionsTransport")
            obj = object.__new__(Transport)
            kw = obj.build_kwargs("gpt-5", [{"role": "system", "content": "Be helpful"}, {"role": "user", "content": "hi"}], tools=[{"name": "lookup"}], reasoning_config={"effort": "low"}, session_id="sess-1", base_url="https://api.openai.com/v1")
            return "%s:%d:%s:%s:%d" % (kw["model"], len(kw["messages"]), "tools" in kw, kw.get("tool_choice"), len(kw.get("prompt_cache_key") or ""))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
