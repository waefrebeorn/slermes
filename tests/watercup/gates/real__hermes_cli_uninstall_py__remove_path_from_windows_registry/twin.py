"""twin for hermes_cli/uninstall.py:remove_path_from_windows_registry."""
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
    PY_FN = "remove_path_from_windows_registry"
    C_FN = "remove_path_from_windows_registry"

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
            state = {"path": "C:" + bs + "Users" + bs + "x" + bs + "hermes" + bs + "git" + bs + "cmd;C:" + bs + "Windows" + bs + "System32;C:" + bs + "Users" + bs + "x" + bs + "hermes" + bs + "node", "set": []}
            class _Key:
                def __enter__(self):
                    return "key"
                def __exit__(self, *a):
                    return False
            fake.OpenKey = lambda *a, **k: _Key()
            def _query(key, name):
                if name == "Path":
                    return (state["path"], 2)
                raise FileNotFoundError(name)
            fake.QueryValueEx = _query
            fake.SetValueEx = lambda key, name, res, typ, val: state["set"].append(val)
            try:
                sys.modules["winreg"] = fake
                removed = mod.remove_path_from_windows_registry(Path("C:/Users/x/hermes"))
                return "%s:%s" % (",".join(removed), state["set"][0] if state["set"] else "-")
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
