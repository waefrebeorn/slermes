"""twin for hermes_cli/gateway.py:print_systemd_scope_conflict_warning."""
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
    PY_FN = "print_systemd_scope_conflict_warning"
    C_FN = "print_systemd_scope_conflict_warning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        lines = []
        saved_scopes = mod.get_installed_systemd_scopes
        saved_warn = mod.print_warning
        saved_info = mod.print_info
        try:
            mod.get_installed_systemd_scopes = lambda: list(fx.get("scopes") or [])
            mod.print_warning = lambda msg: lines.append(str(msg))
            mod.print_info = lambda msg: lines.append(str(msg))
            self._fn()
            out = "|".join(lines).replace("hermes gateway uninstall", "slermes gateway uninstall")
            return out
        finally:
            mod.get_installed_systemd_scopes = saved_scopes
            mod.print_warning = saved_warn
            mod.print_info = saved_info

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
