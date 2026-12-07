"""twin for hermes_cli/gateway_launchd.py:_wait_for_launchd_service_pid."""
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
    PY_FN = "_wait_for_launchd_service_pid"
    C_FN = "_wait_for_launchd_service_pid"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        gw_mod = None
        try:
            import hermes_cli.gateway as _gw
            gw_mod = _gw
            saved = getattr(_gw, "_launchd_print_service_pid", None)
            if saved is not None:
                _gw._launchd_print_service_pid = lambda domain, label: (0, None)
        except Exception:
            pass
        try:
            r = self._fn(fx.get("label") or "x", None, 0.5, domain=fx.get("domain") or "gui/501")
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if gw_mod is not None and saved is not None:
                gw_mod._launchd_print_service_pid = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
