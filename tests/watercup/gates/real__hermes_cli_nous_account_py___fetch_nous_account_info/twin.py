"""twin for hermes_cli/nous_account.py:_fetch_nous_account_info."""
import base64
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
    PY_MODULE = "hermes_cli/nous_account.py"
    PY_FN = "_fetch_nous_account_info"
    C_FN = "_fetch_nous_account_info"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn("t", "http://127.0.0.1:9")
            return str(r)[:60]
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
