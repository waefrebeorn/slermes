"""twin for hermes_cli/gateway_windows.py:_resolve_task_user."""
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
    PY_FN = "_resolve_task_user"
    C_FN = "_resolve_task_user"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("USERNAME", "USER", "LOGNAME", "USERDOMAIN")}
        try:
            for _k in saved:
                _os.environ.pop(_k, None)
            for _k, _v in (fx.get("env") or {}).items():
                _os.environ[_k] = _v
            r = self._fn()
            return "None" if r is None else str(r)
        finally:
            for _k, _v in saved.items():
                if _v is None:
                    _os.environ.pop(_k, None)
                else:
                    _os.environ[_k] = _v

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
