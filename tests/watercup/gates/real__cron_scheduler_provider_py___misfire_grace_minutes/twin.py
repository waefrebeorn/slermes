"""twin for cron/scheduler_provider.py:_misfire_grace_minutes."""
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
    PY_MODULE = "cron/scheduler_provider.py"
    PY_FN = "_misfire_grace_minutes"
    C_FN = "_misfire_grace_minutes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.config")
            fake = types.ModuleType("hermes_cli.config")
            def _cfg_get(cfg, *keys, default=None):
                cur = cfg
                for k in keys:
                    if not isinstance(cur, dict):
                        return default
                    cur = cur.get(k, default)
                return cur
            fake.cfg_get = _cfg_get
            fake.load_config = lambda: {"cron": {"misfire_grace_minutes": 42}}
            try:
                sys.modules["hermes_cli.config"] = fake
                a = mod._misfire_grace_minutes()
                def _boom():
                    raise RuntimeError("cfg down")
                fake.load_config = _boom
                b = mod._misfire_grace_minutes()
                return "%s:%s" % (a, b)
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.config", None)
                else:
                    sys.modules["hermes_cli.config"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
