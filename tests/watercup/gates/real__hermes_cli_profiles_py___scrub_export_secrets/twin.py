"""twin for hermes_cli/profiles.py:_scrub_export_secrets."""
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
    PY_FN = "_scrub_export_secrets"
    C_FN = "_scrub_export_secrets"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            d = Path(tempfile.mkdtemp(prefix="ve-scrub-"))
            staged = d / "staged"
            staged.mkdir(parents=True)
            (staged / "config.yaml").write_text("api_key: sk-1234567890abcdefghij\nnormal: hello\n", encoding="utf-8")
            (staged / "secret.json").write_text(json.dumps({"token": {"encoding": "plain", "value": "supersecret"}}), encoding="utf-8")
            (staged / "data.bin").write_bytes(b"sk-1234567890abcdefghij")
            mod._scrub_export_secrets(staged)
            cfg = (staged / "config.yaml").read_text(encoding="utf-8")
            js = (staged / "secret.json").read_text(encoding="utf-8")
            binb = (staged / "data.bin").read_bytes()
            return "%s:%s:%s:%s" % ("sk-1234567890abcdefghij" not in cfg, ("supersecret" not in js and "***" in js), binb == b"sk-1234567890abcdefghij", "normal: hello" in cfg)
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
