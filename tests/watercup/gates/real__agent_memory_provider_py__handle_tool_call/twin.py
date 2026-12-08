"""twin for agent/memory_provider.py:handle_tool_call."""
import json
import logging
import os
import re
import sqlite3
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/memory_provider.py"
    PY_FN = "handle_tool_call"
    C_FN = "handle_tool_call"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            Base = vars(self._mod).get("MemoryProvider")
            if Base is None:
                return "noclass"
            class _P(Base):
                @property
                def name(self):
                    return "probe"
                def is_available(self):
                    return True
                def initialize(self, session_id, **kw):
                    self._sid = session_id
                def get_tool_schemas(self):
                    return [{"name": "probe_tool"}]
            obj = _P()
            try:
                obj.handle_tool_call("nope", {})
                return "no-raise"
            except NotImplementedError as exc:
                return "%s:%s" % (type(exc).__name__, ("nope" in str(exc)) and ("probe" in str(exc)))
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
