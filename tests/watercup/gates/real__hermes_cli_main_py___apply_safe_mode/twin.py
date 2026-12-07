"""twin for hermes_cli/main.py:_apply_safe_mode."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/main.py"
    PY_FN = "_apply_safe_mode"
    C_FN = "_apply_safe_mode"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import os as _os
        saved = {k: _os.environ.get(k) for k in ("HERMES_SAFE_MODE", "HERMES_IGNORE_USER_CONFIG", "HERMES_IGNORE_RULES")}
        try:
            for k in saved:
                _os.environ.pop(k, None)
            args = types.SimpleNamespace(safe_mode=bool(fx.get("safe_mode")))
            self._fn(args)
            return "%s|%s|%s" % (_os.environ.get("HERMES_SAFE_MODE", "-"), _os.environ.get("HERMES_IGNORE_USER_CONFIG", "-"), _os.environ.get("HERMES_IGNORE_RULES", "-"))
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
