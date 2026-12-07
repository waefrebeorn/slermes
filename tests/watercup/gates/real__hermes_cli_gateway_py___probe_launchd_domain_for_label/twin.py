"""twin for hermes_cli/gateway_launchd.py:_probe_launchd_domain_for_label."""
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
    PY_FN = "_probe_launchd_domain_for_label"
    C_FN = "_probe_launchd_domain_for_label"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        _had_uid = hasattr(os, "getuid")
        _saved_uid = getattr(os, "getuid", None)
        try:
            os.getuid = lambda: 501
            try:
                r = self._fn(fx.get("label") or "x")
                return str(r)
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if _had_uid:
                os.getuid = _saved_uid
            else:
                del os.getuid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
