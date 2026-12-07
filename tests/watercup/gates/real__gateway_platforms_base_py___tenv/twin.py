"""twin for gateway/platforms/base.py:_tenv."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase


class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/base.py"
    PY_FN = "_tenv"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import tools.terminal_scope as _ts
        saved = _ts.terminal_env
        try:
            _ts.terminal_env = lambda name, default="": fx.get("value") if fx.get("value") is not None else default
            return self._fn(fx.get("name") or "", fx.get("default") or "")
        finally:
            _ts.terminal_env = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
