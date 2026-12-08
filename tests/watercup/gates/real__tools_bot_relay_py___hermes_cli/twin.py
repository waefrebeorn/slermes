"""twin for tools/bot_relay.py:_hermes_cli."""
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
    PY_FN = "_hermes_cli"
    C_FN = "_hermes_cli"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import importlib as _il
            mod = self._mod
            sm = _il.import_module("hermes_cli._startup_fast")
            orig = sm.project_root_str
            d = Path(tempfile.mkdtemp(prefix="ve-hcli-"))
            name = "hermes.exe" if sys.platform == "win32" else "hermes"
            published = d / ".hermes" / "bin" / name
            published.parent.mkdir(parents=True, exist_ok=True)
            published.write_text("", encoding="utf-8")
            try:
                sm.project_root_str = lambda: str(d)
                r = mod._hermes_cli()
                return "%s:%s" % (r == str(published), r.endswith(name))
            finally:
                sm.project_root_str = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
