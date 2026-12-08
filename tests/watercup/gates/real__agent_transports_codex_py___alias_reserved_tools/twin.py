"""twin for agent/transports/codex.py:_alias_reserved_tools."""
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
    PY_FN = "_alias_reserved_tools"
    C_FN = "_alias_reserved_tools"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            f = self._mod._alias_reserved_tools
            tools = [{"name": "web_search"}, {"name": "lookup"}, {"name": "hermes_web_search"}]
            rewritten, amap = f(tools, ("web_search",))
            return "%s:%s" % (",".join(t["name"] for t in rewritten), amap.get("hermes_web_search_2"))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
