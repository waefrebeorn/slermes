"""twin for hermes_cli/profiles.py:create_profile."""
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
    PY_MODULE = "hermes_cli/profiles.py"
    PY_FN = "create_profile"
    C_FN = "profile_create_profile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-createp-"))
            home = d / "home"
            home.mkdir(parents=True)
            orig_home = mod._get_default_hermes_home
            orig_boot = mod._bootstrap_profile_dir
            orig_reg = mod._maybe_register_gateway_service
            orig_notify = mod._notify_multiplexer
            try:
                mod._get_default_hermes_home = lambda: home
                mod._bootstrap_profile_dir = lambda staging, source_dir=None, sync_imports=False, seed_model=True: Path(staging).mkdir(parents=True, exist_ok=True)
                mod._maybe_register_gateway_service = lambda canon: None
                mod._notify_multiplexer = lambda canon: None
                result = mod.create_profile("AgentX")
                expected = home / "profiles" / "agentx"
                return "%s:%s" % (result == expected, expected.is_dir())
            finally:
                mod._get_default_hermes_home = orig_home
                mod._bootstrap_profile_dir = orig_boot
                mod._maybe_register_gateway_service = orig_reg
                mod._notify_multiplexer = orig_notify
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
