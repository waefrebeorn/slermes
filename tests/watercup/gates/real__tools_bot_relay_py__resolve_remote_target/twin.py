"""twin for tools/bot_relay.py:resolve_remote_target."""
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
    PY_FN = "resolve_remote_target"
    C_FN = "resolve_remote_target"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            roster = [{"profile": "default", "handle": "hermes", "connection_id": "conn-a", "title": "CoS Bot"}, {"profile": "agent2", "handle": "agent2", "connection_id": "conn-b", "title": "Helper"}, {"profile": "default", "handle": "hermes", "connection_id": "conn-c", "title": "Other"}]
            a = mod.resolve_remote_target("cos-bot", roster)
            b = mod.resolve_remote_target("hermes@conn-a", roster)
            c = mod.resolve_remote_target("hermes", roster)
            e = mod.resolve_remote_target("nope", roster)
            f = mod.resolve_remote_target("hermes@", roster)
            return "%s|%s|%s|%s|%s" % (a["profile"] if isinstance(a, dict) else a, b["connection_id"] if isinstance(b, dict) else b, c, e, f)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
