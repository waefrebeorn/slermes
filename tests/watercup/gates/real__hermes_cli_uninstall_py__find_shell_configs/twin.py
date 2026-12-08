"""twin for hermes_cli/uninstall.py:find_shell_configs."""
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
    PY_FN = "find_shell_configs"
    C_FN = "find_shell_configs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            found = self._mod.find_shell_configs()
            return ",".join(p.name for p in found)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
