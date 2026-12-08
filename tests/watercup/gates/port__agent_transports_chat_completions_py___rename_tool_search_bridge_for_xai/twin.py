"""twin for agent/transports/chat_completions.py:_rename_tool_search_bridge_for_xai."""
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
    PY_FN = "_rename_tool_search_bridge_for_xai"
    C_FN = "_rename_tool_search_bridge_for_xai"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._rename_tool_search_bridge_for_xai
            tools = [{"type": "function", "function": {"name": "tool_search", "description": "d"}}, {"type": "function", "function": {"name": "lookup"}}]
            rewritten, amap = f(tools)
            return "%s:%s" % (",".join(t["function"]["name"] for t in rewritten), amap.get("hermes_tool_search"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
