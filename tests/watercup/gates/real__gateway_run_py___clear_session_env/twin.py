"""twin for gateway/run.py:_clear_session_env."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/run.py"
    PY_FN = "_clear_session_env"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import gateway.session_context as _sc
        seen = []
        saved = _sc.clear_session_vars
        R = object.__new__(mod.GatewayRunner)
        try:
            _sc.clear_session_vars = lambda tokens: seen.append(list(tokens))
            R._clear_session_env(fx.get("tokens") or [])
            return "cleared:%d" % len(seen[0] if seen else [])
        finally:
            _sc.clear_session_vars = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
