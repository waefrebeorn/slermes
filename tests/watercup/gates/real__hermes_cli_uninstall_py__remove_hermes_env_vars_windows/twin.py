"""twin for hermes_cli/uninstall.py:remove_hermes_env_vars_windows."""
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
    PY_FN = "remove_hermes_env_vars_windows"
    C_FN = "remove_hermes_env_vars_windows"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            bs = chr(92)
            saved = sys.modules.get("winreg")
            fake = types.ModuleType("winreg")
            fake.HKEY_CURRENT_USER = "HKCU"
            fake.KEY_READ = 1
            fake.KEY_WRITE = 2
            deleted = []
            class _Key:
                def __enter__(self):
                    return "key"
                def __exit__(self, *a):
                    return False
            fake.OpenKey = lambda *a, **k: _Key()
            def _query(key, name):
                if name == "HERMES_HOME":
                    return ("C:" + bs + "x", 1)
                raise FileNotFoundError(name)
            fake.QueryValueEx = _query
            fake.DeleteValue = lambda key, name: deleted.append(name)
            try:
                sys.modules["winreg"] = fake
                removed = mod.remove_hermes_env_vars_windows()
                return "%s:%s" % (",".join(removed), deleted)
            finally:
                if saved is None:
                    sys.modules.pop("winreg", None)
                else:
                    sys.modules["winreg"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
