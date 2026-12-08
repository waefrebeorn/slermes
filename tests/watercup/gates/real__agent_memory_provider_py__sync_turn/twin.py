"""twin for agent/memory_provider.py:sync_turn."""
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
    PY_FN = "sync_turn"
    C_FN = "sync_turn"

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
            v = obj.sync_turn("u text", "a text", session_id="s1", messages=[{"role": "user", "content": "u text"}])
            return "%s:%s" % (type(v).__name__, v is None)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
