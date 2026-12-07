"""twin for hermes_cli/gateway_launchd.py:get_launchd_label."""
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
    PY_FN = "get_launchd_label"
    C_FN = "get_launchd_label"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        gw_mod = None
        try:
            import hermes_cli.gateway as _gw
            gw_mod = _gw
            saved = getattr(_gw, "_profile_suffix", None)
            if saved is not None:
                _gw._profile_suffix = lambda: ""
        except Exception:
            pass
        try:
            r = self._fn()
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if gw_mod is not None and saved is not None:
                gw_mod._profile_suffix = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
