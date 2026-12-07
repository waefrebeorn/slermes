"""twin for hermes_cli/gateway.py:_locate_launchd_gateway_service."""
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
    PY_FN = "_locate_launchd_gateway_service"
    C_FN = "_locate_launchd_gateway_service"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import os as _os
        saved_getuid = getattr(_os, "getuid", None)
        saved_print = mod._launchd_print_service_pid
        seq = [(bool(fx.get("gui_loaded")), fx.get("gui_pid")), (bool(fx.get("user_loaded")), fx.get("user_pid"))]
        try:
            _os.getuid = lambda: int(fx.get("uid") or 501)
            mod._launchd_print_service_pid = lambda domain, label: seq.pop(0)
            r = self._fn(fx.get("label") or "ai.hermes.gateway")
            if r[0] is None:
                return "none|none"
            return "%s|%s" % (r[0], r[1] if r[1] else "none")
        finally:
            if saved_getuid is None:
                try:
                    del _os.getuid
                except AttributeError:
                    pass
            else:
                _os.getuid = saved_getuid
            mod._launchd_print_service_pid = saved_print

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
