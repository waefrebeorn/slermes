"""twin for hermes_cli/uninstall.py:_node_symlink_candidate_dirs."""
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
    PY_FN = "_node_symlink_candidate_dirs"
    C_FN = "_node_symlink_candidate_dirs"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            dirs = self._mod._node_symlink_candidate_dirs()
            return "%d:%s:%s" % (len(dirs), dirs[0].name, dirs[0].parent.name)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
