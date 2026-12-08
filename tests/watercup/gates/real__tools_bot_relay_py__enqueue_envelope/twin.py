"""twin for tools/bot_relay.py:enqueue_envelope."""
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
    PY_FN = "enqueue_envelope"
    C_FN = "enqueue_envelope"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-enq-"))
            target = {"connection_id": "conn-a", "profile": "agent2", "handle": "agent2"}
            env = mod.enqueue_envelope(d, target=target, message="hello there", sender_profile="default", sender_handle="hermes")
            exists = len(list((mod.relay_root(d) / "outbox").glob("*.json")))
            mod.write_remote_roster(d, [{"profile": "agent2", "handle": "agent2", "connection_id": "conn-a", "online": False}])
            err = "none"
            reason = "none"
            try:
                mod.enqueue_envelope(d, target=target, message="again", sender_profile="default", sender_handle="hermes")
            except Exception as exc:
                err = type(exc).__name__
                reason = getattr(exc, "reason", "-")
            return "%d:%s:%s:%s:%s:%d" % (len(env["id"]), env["target_profile"], env["message"], err, reason, exists)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
