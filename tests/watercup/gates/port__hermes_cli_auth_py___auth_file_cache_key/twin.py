"""twin for hermes_cli/auth.py:_auth_file_cache_key."""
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
    PY_FN = "_auth_file_cache_key"
    C_FN = "_auth_file_cache_key"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        missing = td / "auth.json"
        saved_path = getattr(mod, "_auth_file_path", None)
        saved_key = getattr(mod, "_resolved_key", None)
        try:
            if saved_path is not None:
                mod._auth_file_path = lambda: missing
            if saved_key is not None:
                mod._resolved_key = lambda p: "KEY"
            r = self._fn()
            second = r[1]
            return "%s|%s" % (r[0], second)
        finally:
            if saved_path is not None:
                mod._auth_file_path = saved_path
            if saved_key is not None:
                mod._resolved_key = saved_key

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
