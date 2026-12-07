"""twin for agent/proxy_sources/iron_proxy.py:ensure_management_token."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/proxy_sources/iron_proxy.py"
    PY_FN = "ensure_management_token"
    C_FN = "ensure_management_token"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        token_file = Path(tempfile.mkdtemp()) / "management.token"
        token_file.write_text("tok123")
        saved_dir = getattr(mod, "_proxy_state_dir", None)
        saved_path = getattr(mod, "_management_token_path", None)
        try:
            if saved_dir is not None:
                mod._proxy_state_dir = lambda: token_file.parent
            if saved_path is not None:
                mod._management_token_path = lambda: token_file
            return str(self._fn())
        finally:
            if saved_dir is not None:
                mod._proxy_state_dir = saved_dir
            if saved_path is not None:
                mod._management_token_path = saved_path

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
