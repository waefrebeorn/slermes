"""twin for hermes_cli/console_engine.py:_cron_status."""
import contextlib
import io
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/console_engine.py"
    PY_FN = "_cron_status"
    C_FN = "_cron_status"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        cron_mod = None
        try:
            import hermes_cli.cron as _cron
            cron_mod = _cron
            saved = getattr(_cron, "cron_status", None)
            if saved is not None:
                _cron.cron_status = lambda: print("st")
        except Exception:
            pass
        try:
            r = self._fn(object(), fx.get("args") or [])
            return str(r)[:60]
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if cron_mod is not None and saved is not None:
                cron_mod.cron_status = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
