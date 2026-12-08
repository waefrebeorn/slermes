"""twin for hermes_cli/profiles.py:_read_distribution_meta."""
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
    PY_FN = "_read_distribution_meta"
    C_FN = "_read_distribution_meta"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-rdm-"))
            pd = d / "prof"
            pd.mkdir(parents=True)
            (pd / "distribution.yaml").write_text("name: dist\nversion: '1.2'\nsource: github\n", encoding="utf-8")
            a = mod._read_distribution_meta(pd)
            b = mod._read_distribution_meta(d / "nope")
            return "%s:%s:%s|%s:%s:%s" % (a[0], a[1], a[2], b[0], b[1], b[2])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
