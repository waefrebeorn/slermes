"""twin for hermes_cli/web_routers/profiles.py:post_profiles_sessions_pull_requests."""
import json
import os
import sys
import tempfile
import threading
import types
from collections import OrderedDict
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/web_routers/profiles.py"
    PY_FN = "post_profiles_sessions_pull_requests"
    C_FN = "post_profiles_sessions_pull_requests"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            r = self._fn()
            return "None" if r is None else "value:%s" % type(r).__name__
        except Exception as exc:
            return "exc:%s" % type(exc).__name__


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
