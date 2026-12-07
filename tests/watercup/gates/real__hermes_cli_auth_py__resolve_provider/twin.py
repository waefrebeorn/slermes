"""twin for hermes_cli/auth.py:resolve_provider."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/auth.py"
    PY_FN = "resolve_provider"
    C_FN = "resolve_provider"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        saved_env = os.environ.get("HERMES_PROVIDER")
        try:
            if fx.get("provider"):
                os.environ["HERMES_PROVIDER"] = fx.get("provider")
            try:
                r = self._fn(fx.get("requested") or fx.get("provider"))
            except TypeError:
                r = self._fn()
            return str(r)
        finally:
            if saved_env is None:
                os.environ.pop("HERMES_PROVIDER", None)
            else:
                os.environ["HERMES_PROVIDER"] = saved_env

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
