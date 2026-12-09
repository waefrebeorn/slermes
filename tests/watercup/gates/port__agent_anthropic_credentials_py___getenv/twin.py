"""twin for agent/anthropic_credentials.py:_getenv."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/anthropic_credentials.py"
    PY_FN = "_getenv"
    C_FN = "_getenv"

    def call(self, inp, inputs, idx=0):
        # Seam: _get_secret stubbed as a plain process-env read (the
        # unscoped path of agent/secret_scope.get_secret), instead of
        # the previous always-None stub which forced the default arm
        # on every case. Per-case "env" field sets/unsets the var in
        # os.environ for this call only (restored after), mirroring
        # the harness setenv/unsetenv before calling the C port.
        fx = json.loads(inp)
        mod = self._mod
        name = fx.get("name") or "NOPE_XYZ"
        saved = getattr(mod, "_get_secret", None)
        had_env = name in os.environ
        old_env = os.environ.get(name)
        try:
            if "env" in fx:
                os.environ[name] = fx["env"]
            else:
                os.environ.pop(name, None)
            if saved is not None:
                mod._get_secret = lambda n, default="": os.environ.get(n)
            return str(self._fn(name, fx.get("default") or "dflt"))
        finally:
            if had_env:
                os.environ[name] = old_env
            else:
                os.environ.pop(name, None)
            if saved is not None:
                mod._get_secret = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
