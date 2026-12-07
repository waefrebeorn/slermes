"""twin for hermes_cli/gateway_windows.py:_prepend_pythonpath."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway_windows.py"
    PY_FN = "_prepend_pythonpath"
    C_FN = "_prepend_pythonpath"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved_pp = _os.environ.get("PYTHONPATH")
        try:
            if fx.get("existing_pp") is None:
                _os.environ.pop("PYTHONPATH", None)
            else:
                _os.environ["PYTHONPATH"] = fx.get("existing_pp")
            env = {}
            self._fn(env, list(fx.get("entries") or []))
            return str(env.get("PYTHONPATH"))
        finally:
            if saved_pp is None:
                _os.environ.pop("PYTHONPATH", None)
            else:
                _os.environ["PYTHONPATH"] = saved_pp

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
