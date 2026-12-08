"""twin for hermes_cli/update_cmd_fleet.py:_receipt_reports_stale_runtime."""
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
    PY_MODULE = "hermes_cli/update_cmd_fleet.py"
    PY_FN = "_receipt_reports_stale_runtime"
    C_FN = "_receipt_reports_stale_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            mod = self._mod
            saved = {k: sys.modules.get(k) for k in ("hermes_cli.update_cmd", "hermes_cli.update_receipt")}
            fake_cmd = types.ModuleType("hermes_cli.update_cmd")
            fake_cmd._current_checkout_sha = lambda: "sha-new"
            fake_rec = types.ModuleType("hermes_cli.update_receipt")
            fake_rec.row_is_external = lambda e: bool(e.get("external"))
            try:
                sys.modules["hermes_cli.update_cmd"] = fake_cmd
                sys.modules["hermes_cli.update_receipt"] = fake_rec
                f = mod._receipt_reports_stale_runtime
                a = f({"fleet": [{"state": "stale", "code_sha": "sha-new"}]}, "sha-new")
                b = f({"fleet": [{"state": "current", "code_sha": "sha-old"}]}, "sha-new")
                c = f({"fleet": [{"state": "stale", "code_sha": "sha-old", "external": True}]}, "sha-new")
                e = f({"exit_code": 0, "plan": {"runtimes": [{"code_sha": "sha-old"}]}}, "sha-new")
                g = f({"exit_code": 1, "plan": {"runtimes": [{"code_sha": "sha-old"}]}}, "sha-new")
                return "%s:%s:%s:%s:%s" % (a, b, c, e, g)
            finally:
                for _k, _v in saved.items():
                    if _v is None:
                        sys.modules.pop(_k, None)
                    else:
                        sys.modules[_k] = _v
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
