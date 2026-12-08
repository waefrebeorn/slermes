"""twin for agent/transports/codex.py:convert_tools."""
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
    PY_FN = "convert_tools"
    C_FN = "convert_tools"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("agent.codex_responses_adapter")
            fake = types.ModuleType("agent.codex_responses_adapter")
            fake._responses_tools = lambda tools: ["conv:" + str(len(tools or []))]
            Transport = vars(mod).get("ResponsesApiTransport")
            obj = object.__new__(Transport)
            try:
                sys.modules["agent.codex_responses_adapter"] = fake
                out = obj.convert_tools([{"name": "a"}, {"name": "b"}])
                return ",".join(out)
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
