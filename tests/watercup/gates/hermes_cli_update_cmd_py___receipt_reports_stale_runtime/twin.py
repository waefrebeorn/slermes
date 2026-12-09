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
            saved = {k: sys.modules.get(k) for k in ("hermes_cli.update_cmd",)}
            fake_cmd = types.ModuleType("hermes_cli.update_cmd")
            # Strengthened: the generated twin rendered five fixed
            # receipts, with a fake row_is_external (e.get("external"))
            # that diverges from the real predicate (state == "external").
            # Pass fixture values; keep the real row_is_external.
            fake_cmd._current_checkout_sha = lambda: fx.get("current_sha", "sha-new")
            try:
                sys.modules["hermes_cli.update_cmd"] = fake_cmd
                f = mod._receipt_reports_stale_runtime
                return str(f(fx.get("receipt"), fx.get("expected_sha")))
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
