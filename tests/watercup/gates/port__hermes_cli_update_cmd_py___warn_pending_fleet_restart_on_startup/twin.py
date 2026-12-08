"""twin for hermes_cli/update_cmd_fleet.py:_warn_pending_fleet_restart_on_startup."""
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
    PY_FN = "_warn_pending_fleet_restart_on_startup"
    C_FN = "_warn_pending_fleet_restart_on_startup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            saved_rec = sys.modules.get("hermes_cli.update_receipt")
            saved_srv = sys.modules.get("hermes_cli.update_serve_obligations")
            rec = types.ModuleType("hermes_cli.update_receipt")
            rec.read_latest_receipt = lambda: {"exit_code": 0}
            srv = types.ModuleType("hermes_cli.update_serve_obligations")
            srv.retain_receipt_manual_serves = lambda r: []
            seen = []
            srv.warn_pending_manual_serves = lambda startup=False, pending_manual=None: seen.append("warned-manual")
            orig_owes = mod._update_owes_fleet_restart
            try:
                sys.modules["hermes_cli.update_receipt"] = rec
                sys.modules["hermes_cli.update_serve_obligations"] = srv
                mod._update_owes_fleet_restart = lambda receipt=None, pending_manual=None: True
                buf = io.StringIO()
                with _ctx.redirect_stderr(buf):
                    mod._warn_pending_fleet_restart_on_startup()
                return "%s:%s" % ("did not restart" in buf.getvalue(), seen)
            finally:
                mod._update_owes_fleet_restart = orig_owes
                for _k, _v in (("hermes_cli.update_receipt", saved_rec), ("hermes_cli.update_serve_obligations", saved_srv)):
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
