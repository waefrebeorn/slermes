"""twin for hermes_cli/gateway.py:_probe_launchd_service_running."""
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
    PY_FN = "_probe_launchd_service_running"
    C_FN = "_probe_launchd_service_running"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        import tempfile
        td = Path(tempfile.mkdtemp())
        plist = td / "ai.hermes.gateway.plist"
        if fx.get("plist_exists"):
            plist.write_text("x")
        saved_path = mod.get_launchd_plist_path
        saved_label = mod.get_launchd_label
        saved_sup = mod._launchctl_label_supervising_process
        try:
            mod.get_launchd_plist_path = lambda: plist
            mod.get_launchd_label = lambda: "ai.hermes.gateway"
            mod._launchctl_label_supervising_process = lambda label: bool(fx.get("supervising"))
            return "1" if self._fn() else "0"
        finally:
            mod.get_launchd_plist_path = saved_path
            mod.get_launchd_label = saved_label
            mod._launchctl_label_supervising_process = saved_sup

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
