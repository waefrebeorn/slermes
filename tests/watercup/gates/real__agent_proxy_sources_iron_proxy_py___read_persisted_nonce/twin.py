"""twin for agent/proxy_sources/iron_proxy.py:_read_persisted_nonce."""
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
    PY_FN = "_read_persisted_nonce"
    C_FN = "_read_persisted_nonce"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        missing = Path(tempfile.mkdtemp()) / "iron-proxy.nonce"
        saved = getattr(mod, "_persisted_nonce_path", None)
        try:
            if saved is not None:
                mod._persisted_nonce_path = lambda: missing
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            if saved is not None:
                mod._persisted_nonce_path = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
