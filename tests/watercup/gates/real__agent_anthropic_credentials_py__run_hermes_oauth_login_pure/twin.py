"""twin for agent/anthropic_credentials.py:run_hermes_oauth_login_pure."""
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
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "run_hermes_oauth_login_pure"
    C_FN = "run_hermes_oauth_login_pure"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _fake_wb = types.ModuleType("webbrowser")
        _fake_wb.open_new_tab = lambda url: True
        _saved_wb = sys.modules.get("webbrowser")
        sys.modules["webbrowser"] = _fake_wb
        try:
            r = self._fn()
            return "None" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if _saved_wb is None:
                sys.modules.pop("webbrowser", None)
            else:
                sys.modules["webbrowser"] = _saved_wb

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
