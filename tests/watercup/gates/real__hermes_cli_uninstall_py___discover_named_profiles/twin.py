"""twin for hermes_cli/uninstall.py:_discover_named_profiles."""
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
    PY_MODULE = "hermes_cli/uninstall.py"
    PY_FN = "_discover_named_profiles"
    C_FN = "_discover_named_profiles"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = sys.modules.get("hermes_cli.profiles")
            fake = types.ModuleType("hermes_cli.profiles")
            fake.list_profiles = lambda: [types.SimpleNamespace(is_default=True, name="default"), types.SimpleNamespace(is_default=False, name="work"), types.SimpleNamespace(is_default=False, name="play")]
            try:
                sys.modules["hermes_cli.profiles"] = fake
                r = mod._discover_named_profiles()
                return ",".join(p.name for p in r)
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.profiles", None)
                else:
                    sys.modules["hermes_cli.profiles"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
