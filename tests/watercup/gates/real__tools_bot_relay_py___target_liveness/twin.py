"""twin for tools/bot_relay.py:_target_liveness."""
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
    PY_FN = "_target_liveness"
    C_FN = "_target_liveness"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-live-"))
            base = mod.relay_root(d)
            base.mkdir(parents=True, exist_ok=True)
            (base / "roster.json").write_text(json.dumps({"agents": [{"profile": "agent2", "handle": "agent2", "connection_id": "conn-a", "online": False}, {"profile": "agent3", "handle": "agent3", "connection_id": "conn-a"}]}), encoding="utf-8")
            a = mod._target_liveness(d, {"connection_id": "conn-a", "profile": "agent2"})
            b = mod._target_liveness(d, {"connection_id": "conn-a", "profile": "agent3"})
            c = mod._target_liveness(d, {"connection_id": "conn-a", "profile": "ghost"})
            d2 = Path(tempfile.mkdtemp(prefix="ve-live2-"))
            e = mod._target_liveness(d2, {"connection_id": "conn-a", "profile": "agent2"})
            return "%s|%s|%s|%s" % (a, b, c, e)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
