"""twin for hermes_cli/gateway.py:_raise_user_systemd_unavailable."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_raise_user_systemd_unavailable"
    C_FN = "_raise_user_systemd_unavailable"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        try:
            self._fn(fx.get("username") or "alice", reason=fx.get("reason") or "", fix_hint=fx.get("fix_hint") or "")
            return "no-raise"
        except Exception as e:
            msg = e.args[0] if getattr(e, "args", None) else str(e)
            return str(msg).replace("hermes gateway run", "slermes gateway run")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
