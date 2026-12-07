"""twin for hermes_cli/gateway.py:_default_system_service_user."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_default_system_service_user"
    C_FN = "_default_system_service_user"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("SUDO_USER", "USER", "LOGNAME")}
        try:
            for k in saved:
                _os.environ.pop(k, None)
            for k, v in (fx.get("env") or {}).items():
                _os.environ[k] = v
            r = self._fn()
            return r if r else "none"
        finally:
            for k in saved:
                _os.environ.pop(k, None)
            for k, v in saved.items():
                if v is not None:
                    _os.environ[k] = v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
