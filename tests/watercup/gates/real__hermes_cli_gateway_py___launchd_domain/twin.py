"""twin for hermes_cli/gateway_launchd.py:_launchd_domain."""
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
    PY_FN = "_launchd_domain"
    C_FN = "_launchd_domain"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved = None
        gw_mod = None
        try:
            import hermes_cli.gateway as _gw
            gw_mod = _gw
            saved = getattr(_gw, "_resolved_launchd_domain", None)
            _gw._resolved_launchd_domain = "gui/501"
        except Exception:
            pass
        try:
            r = self._fn()
            return str(r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__
        finally:
            if gw_mod is not None:
                gw_mod._resolved_launchd_domain = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
