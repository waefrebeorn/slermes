"""twin for agent/transports/chat_completions.py:normalize_response."""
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
    PY_FN = "normalize_response"
    C_FN = "normalize_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Transport = vars(mod).get("ChatCompletionsTransport")
            obj = object.__new__(Transport)
            resp = types.SimpleNamespace(
                choices=[types.SimpleNamespace(
                    message=types.SimpleNamespace(
                        content="hello",
                        reasoning_content="think-out",
                        reasoning_details=[{"type": "summary", "text": "t"}],
                        tool_calls=[types.SimpleNamespace(id="call-1", function=types.SimpleNamespace(name="lookup", arguments="{\"q\":\"x\"}"))],
                    ),
                    finish_reason="tool_calls",
                )],
                usage=types.SimpleNamespace(prompt_tokens=3, completion_tokens=2, total_tokens=5),
            )
            res = obj.normalize_response(resp)
            return "%s:%s:%s:%s:%s" % (res.content, res.tool_calls[0].name, res.finish_reason, res.reasoning, res.usage.completion_tokens if res.usage else None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
