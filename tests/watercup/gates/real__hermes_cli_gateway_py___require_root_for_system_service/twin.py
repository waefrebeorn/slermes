"""twin for hermes_cli/gateway.py:_require_root_for_system_service."""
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
    PY_FN = "_require_root_for_system_service"
    C_FN = "_require_root_for_system_service"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_geteuid = getattr(_os, "geteuid", None)
        try:
            _os.geteuid = lambda: 0 if fx.get("is_root") else 1000
            try:
                self._fn(fx.get("action") or "install")
                return "ok"
            except Exception as e:
                args = getattr(e, "args", ())
                return "%s|%s|%s" % (type(e).__name__, args[0] if args else "", args[1] if len(args) > 1 else "")
        finally:
            if saved_geteuid is None:
                try:
                    del _os.geteuid
                except AttributeError:
                    pass
            else:
                _os.geteuid = saved_geteuid

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
