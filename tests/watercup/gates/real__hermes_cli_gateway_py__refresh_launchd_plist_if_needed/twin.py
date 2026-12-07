"""twin for hermes_cli/gateway_launchd.py:refresh_launchd_plist_if_needed."""
import contextlib
import io
import json
import os
import subprocess
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_launchd.py"
    PY_FN = "refresh_launchd_plist_if_needed"
    C_FN = "refresh_launchd_plist_if_needed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_rewrite_stale_launchd_plist", None)
        try:
            if saved is not None:
                mod._rewrite_stale_launchd_plist = lambda: False
            return str(self._fn())
        finally:
            if saved is not None:
                mod._rewrite_stale_launchd_plist = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
