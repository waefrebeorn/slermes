"""twin for tools/bot_relay.py:waiter_command."""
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
    PY_MODULE = "tools/bot_relay.py"
    PY_FN = "waiter_command"
    C_FN = "waiter_command"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-waiter-"))
            env = {"id": "a" * 32, "target_handle": "agent2", "target_connection": "conn-a"}
            cmd = mod.waiter_command(d, env)
            return "%s:%s:%s:%s" % ("--wait-reply" in cmd, "bot_relay/replies/" in cmd, "a" * 32 in cmd, chr(92) not in cmd)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
