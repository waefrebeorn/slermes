"""twin for tools/mcp/oauth.py:_configure_callback_port."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/mcp/oauth.py"
    PY_FN = "_configure_callback_port"
    C_FN = "_configure_callback_port"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "get_dashboard_oauth_flow", None)
        cfg = {}
        try:
            if saved is not None:
                mod.get_dashboard_oauth_flow = lambda: types.SimpleNamespace(redirect_uri="https://dash.example/cb")
            r = self._fn(cfg)
            return "port:%s" % cfg.get("_resolved_port")
        finally:
            if saved is not None:
                mod.get_dashboard_oauth_flow = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
