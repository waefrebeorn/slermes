"""twin for tools/computer_use/cua_backend.py:set_agent_cursor_enabled."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend.py"
    PY_FN = "set_agent_cursor_enabled"
    C_FN = "set_agent_cursor_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            Backend = vars(mod).get("CuaDriverBackend")
            obj = object.__new__(Backend)
            seen = []
            def _cap(name, args, inject_session=True):
                seen.append((name, dict(args), inject_session))
                return "acted"
            obj._action = _cap
            obj.set_agent_cursor_enabled(True)
            obj.set_agent_cursor_enabled(False, cursor_id="cid")
            return "%s:%s:%s:%s:%s" % (seen[0][1].get("enabled"), "cursor_id" in seen[0][1], seen[1][1].get("enabled"), seen[1][1].get("cursor_id"), seen[0][0])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
