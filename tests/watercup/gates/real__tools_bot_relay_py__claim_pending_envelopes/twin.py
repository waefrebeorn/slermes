"""twin for tools/bot_relay.py:claim_pending_envelopes."""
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
    PY_FN = "claim_pending_envelopes"
    C_FN = "claim_pending_envelopes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-claim-"))
            target = {"connection_id": "conn-a", "profile": "agent2", "handle": "agent2"}
            orig_ttl = mod._envelope_ttl_seconds
            try:
                mod._envelope_ttl_seconds = lambda: 60
                e1 = mod.enqueue_envelope(d, target=target, message="fresh one", sender_profile="default", sender_handle="hermes")
                base = mod.relay_root(d)
                stale_id = "a" * 32
                (base / "outbox" / (stale_id + ".json")).write_text(json.dumps({"id": stale_id, "created_at": int(time.time()) - 100000, "target_handle": "agent2", "target_connection": "conn-a", "message": "old"}), encoding="utf-8")
                claimed = mod.claim_pending_envelopes(d)
                reply_path = base / "replies" / (stale_id + ".json")
                reason = json.loads(reply_path.read_text(encoding="utf-8"))["reason"] if reply_path.exists() else "-"
                remaining = len(list((base / "outbox").glob("*.json")))
                return "%d:%s:%s:%d" % (len(claimed), claimed[0]["id"] == e1["id"] if claimed else False, reason, remaining)
            finally:
                mod._envelope_ttl_seconds = orig_ttl
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
