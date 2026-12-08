"""twin for tools/bot_relay.py:cleanup_bot_relay_artifacts."""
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
    PY_FN = "cleanup_bot_relay_artifacts"
    C_FN = "cleanup_bot_relay_artifacts"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-clean-"))
            root_tmp = d / "home"
            base = mod.relay_root(root_tmp)
            (base / "claimed").mkdir(parents=True, exist_ok=True)
            old = base / "claimed" / "old.json"
            old.write_text("{}", encoding="utf-8")
            t = time.time() - 7 * 3600
            os.utime(old, (t, t))
            orig_home = mod._default_home
            orig_root = mod._hermes_root
            try:
                mod._default_home = lambda: root_tmp
                mod._hermes_root = lambda p: root_tmp
                n = mod.cleanup_bot_relay_artifacts()
                return "%d:%s" % (n, old.exists())
            finally:
                mod._default_home = orig_home
                mod._hermes_root = orig_root
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
