"""twin for agent/transports/codex.py:normalize_response."""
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
    PY_FN = "normalize_response"
    C_FN = "normalize_response"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.codex_responses_adapter")
            fake = types.ModuleType("agent.codex_responses_adapter")
            msg = types.SimpleNamespace(content="hi there", reasoning="think", reasoning_details=None, codex_reasoning_items=[{"type": "reasoning"}], tool_calls=[types.SimpleNamespace(id="call-1", function=types.SimpleNamespace(name="hermes_web_search", arguments="{\"q\":\"x\"}"), call_id="call-1")])
            fake._normalize_codex_response = lambda response, issuer_kind=None, issuer_model=None: (msg, "stop")
            Transport = vars(mod).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            try:
                sys.modules["agent.codex_responses_adapter"] = fake
                res = obj.normalize_response(object())
                return "%s:%s:%s:%s" % (res.content, res.tool_calls[0].name, res.finish_reason, res.reasoning)
            finally:
                if saved is None:
                    sys.modules.pop("agent.codex_responses_adapter", None)
                else:
                    sys.modules["agent.codex_responses_adapter"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
