"""twin for agent/proxy_sources/iron_proxy.py:ensure_ca_cert."""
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
    PY_FN = "ensure_ca_cert"
    C_FN = "ensure_ca_cert"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        state = Path(tempfile.mkdtemp())
        (state / "ca.crt").write_text("crt")
        (state / "ca.key").write_text("key")
        saved = getattr(mod, "_proxy_state_dir", None)
        try:
            if saved is not None:
                mod._proxy_state_dir = lambda: state
            r = self._fn()
            return "%s|%s" % (Path(r[0]).name, Path(r[1]).name)
        finally:
            if saved is not None:
                mod._proxy_state_dir = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
