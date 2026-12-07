"""twin for hermes_cli/auth.py:_auth_file_path."""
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
    PY_FN = "_auth_file_path"
    C_FN = "_auth_file_path"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile as _tf
        td = Path(_tf.mkdtemp())
        saved_home = getattr(mod, "get_hermes_home", None)
        saved_pt = os.environ.pop("PYTEST_CURRENT_TEST", None)
        try:
            if saved_home is not None:
                mod.get_hermes_home = lambda: td
            r = self._fn()
            return "ok" if str(r).endswith("auth.json") and td.name in str(r) else "other:%s" % r
        finally:
            if saved_home is not None:
                mod.get_hermes_home = saved_home
            if saved_pt is not None:
                os.environ["PYTEST_CURRENT_TEST"] = saved_pt

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
