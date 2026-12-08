"""twin for hermes_cli/profiles.py:_read_config_model."""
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
    PY_FN = "_read_config_model"
    C_FN = "profile_read_config_model"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-rcm-"))
            pd = d / "prof"
            pd.mkdir(parents=True)
            (pd / "config.yaml").write_text("model:\n  default: gpt-x\n  provider: openai\n", encoding="utf-8")
            a = mod._read_config_model(pd)
            (pd / "config.yaml").write_text("model: gpt-y\n", encoding="utf-8")
            b = mod._read_config_model(pd)
            missing = mod._read_config_model(d / "nope")
            return "%s:%s|%s:%s|%s:%s" % (a[0], a[1], b[0], b[1], missing[0], missing[1])
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
