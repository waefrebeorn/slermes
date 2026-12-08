"""twin for tools/bot_relay.py:remote_target_forms."""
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
    PY_FN = "remote_target_forms"
    C_FN = "remote_target_forms"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            roster = [{"profile": "default", "handle": "hermes", "connection_id": "conn-a", "title": "CoS Bot"}, {"profile": "agent2", "handle": "agent2", "connection_id": "conn-b", "title": ""}]
            forms = mod.remote_target_forms(roster, frozenset({"hermes"}))
            return ",".join(forms)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
