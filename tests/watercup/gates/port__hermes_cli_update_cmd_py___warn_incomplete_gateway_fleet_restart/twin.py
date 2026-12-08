"""twin for hermes_cli/update_cmd_fleet.py:_warn_incomplete_gateway_fleet_restart."""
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
    PY_FN = "_warn_incomplete_gateway_fleet_restart"
    C_FN = "uc_warn_incomplete_gateway_fleet_restart"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        try:
            import contextlib as _ctx
            mod = self._mod
            saved = sys.modules.get("hermes_cli.gateway")
            fake = types.ModuleType("hermes_cli.gateway")
            fake.is_macos = lambda: False
            try:
                sys.modules["hermes_cli.gateway"] = fake
                buf = io.StringIO()
                with _ctx.redirect_stdout(buf):
                    mod._warn_incomplete_gateway_fleet_restart(["hermes-gateway", "ai.hermes.gateway", "hermes-gateway"])
                    mod._warn_incomplete_gateway_fleet_restart([])
                out = buf.getvalue()
                return "%s:%s:%s" % (out.count("- hermes-gateway") == 1, "launchctl kickstart" in out, "some units were not restarted" in out)
            finally:
                if saved is None:
                    sys.modules.pop("hermes_cli.gateway", None)
                else:
                    sys.modules["hermes_cli.gateway"] = saved
        except BaseException as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
