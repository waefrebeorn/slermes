"""twin for hermes_cli/gateway_windows.py:_install_choice_from_env."""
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
    PY_FN = "_install_choice_from_env"
    C_FN = "_install_choice_from_env"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        name = fx.get("name") or "HERMES_GATEWAY_INSTALL_START_NOW"
        saved = _os.environ.get(name)
        try:
            if fx.get("value") is None:
                _os.environ.pop(name, None)
            else:
                _os.environ[name] = fx.get("value")
            return str(self._fn(name))
        finally:
            if saved is None:
                _os.environ.pop(name, None)
            else:
                _os.environ[name] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
