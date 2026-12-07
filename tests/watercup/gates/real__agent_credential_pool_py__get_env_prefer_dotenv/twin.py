"""twin for agent/credential_pool.py:get_env_prefer_dotenv."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/credential_pool.py"
    PY_FN = "get_env_prefer_dotenv"
    C_FN = "get_env_prefer_dotenv"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_env = getattr(mod, "load_env", None)
        saved_secret = getattr(mod, "_get_secret", None)
        try:
            if saved_env is not None:
                mod.load_env = lambda: dict(fx.get("env_file") or {})
            if saved_secret is not None:
                mod._get_secret = lambda key, default="": fx.get("scoped") or default
            return str(self._fn(fx.get("key") or "MY_KEY"))
        finally:
            if saved_env is not None:
                mod.load_env = saved_env
            if saved_secret is not None:
                mod._get_secret = saved_secret

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
