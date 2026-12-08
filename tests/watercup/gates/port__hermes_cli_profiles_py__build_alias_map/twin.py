"""twin for hermes_cli/profiles.py:build_alias_map."""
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
    PY_FN = "build_alias_map"
    C_FN = "profile_alias_map_next"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-alias-"))
            w = d / "bin"
            w.mkdir(parents=True)
            (w / "myalias").write_text("hermes -p work\n", encoding="utf-8")
            (w / "work").write_text("hermes -p work\n", encoding="utf-8")
            (w / "other.bat").write_text("hermes -p otherprof\n", encoding="utf-8")
            (w / "junk.txt").write_text("hermes -p junkprof\n", encoding="utf-8")
            (w / "binfile").write_bytes(b"\xff\xfe hermes -p binprof")
            orig = mod._get_wrapper_dir
            try:
                mod._get_wrapper_dir = lambda: w
                m = mod.build_alias_map()
                return ",".join("%s=%s" % (k, v) for k, v in sorted(m.items()))
            finally:
                mod._get_wrapper_dir = orig
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
