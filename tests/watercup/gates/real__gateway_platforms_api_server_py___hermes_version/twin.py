"""twin for gateway/platforms/api_server.py:_hermes_version."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "gateway/platforms/api_server.py"
    PY_FN = "_hermes_version"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import hermes_cli.version_info as _vi
        saved = _vi.get_version_info
        try:
            _vi.get_version_info = lambda: types.SimpleNamespace(base_version=fx.get("version") or "")
            return self._fn()
        finally:
            _vi.get_version_info = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
