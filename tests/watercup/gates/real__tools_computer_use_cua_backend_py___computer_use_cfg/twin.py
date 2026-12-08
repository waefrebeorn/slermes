"""twin for tools/computer_use/cua_backend.py:_computer_use_cfg."""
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
import types
from datetime import datetime, timedelta, timezone, UTC
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/computer_use/cua_backend.py"
    PY_FN = "_computer_use_cfg"
    C_FN = "_computer_use_cfg"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import importlib as _il
            mod = self._mod
            cfgmod = _il.import_module("hermes_cli.config")
            orig = cfgmod.load_config
            try:
                cfgmod.load_config = lambda: {"computer_use": {"no_overlay": True}}
                a = mod._computer_use_cfg()
                cfgmod.load_config = lambda: {"other": 1}
                b = mod._computer_use_cfg()
                return "%s:%d" % (a.get("no_overlay"), len(b))
            finally:
                cfgmod.load_config = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
